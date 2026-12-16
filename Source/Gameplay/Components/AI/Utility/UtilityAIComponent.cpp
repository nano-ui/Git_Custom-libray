#include "UtilityAIComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <Engine\Core\MacroTracy.h>

namespace
{
	//デバッグ表示：ボーナス条件の帯の色（条件の順番で使い回す）
	constexpr ImU32 DEBUG_BONUS_COLORS[] =
	{
		IM_COL32(90, 190, 120, 255),	//緑
		IM_COL32(200, 110, 200, 255),	//紫
		IM_COL32(90, 170, 220, 255),	//水色
		IM_COL32(220, 130, 80, 255),	//橙
	};
	constexpr int DEBUG_BONUS_COLOR_COUNT = 4;

	//デバッグ表示：履歴グラフの線の色（行動の登録順で使い回す）
	constexpr ImU32 DEBUG_LINE_COLORS[] =
	{
		IM_COL32(240, 90, 90, 255),		//赤
		IM_COL32(90, 150, 240, 255),	//青
		IM_COL32(120, 210, 110, 255),	//緑
		IM_COL32(230, 200, 60, 255),	//黄
	};
	constexpr int DEBUG_LINE_COLOR_COUNT = 4;

	constexpr ImU32 DEBUG_BASE_COLOR = IM_COL32(110, 130, 160, 255);		//基礎部分（必須条件×重み）の色
	constexpr ImU32 DEBUG_INERTIA_COLOR = IM_COL32(230, 200, 60, 255);		//維持ボーナスの色
	constexpr ImU32 DEBUG_BACKGROUND_COLOR = IM_COL32(40, 40, 40, 255);		//帯・グラフの背景色
	constexpr ImU32 DEBUG_THRESHOLD_COLOR = IM_COL32(240, 70, 70, 255);		//境目の印の色
	constexpr ImU32 DEBUG_CURRENT_COLOR = IM_COL32(255, 255, 255, 255);		//現在値の印の色
	constexpr ImU32 DEBUG_KEEP_ZONE_COLOR = IM_COL32(45, 120, 70, 255);		//境目：今の行動が続く範囲（緑）
	constexpr ImU32 DEBUG_STAY_ZONE_COLOR = IM_COL32(55, 60, 70, 255);		//境目：選ばれないまま変わらない範囲（灰）
	constexpr ImU32 DEBUG_SWITCH_ZONE_COLOR = IM_COL32(150, 45, 45, 255);	//境目：入ると行動が切り替わる範囲（赤）
	constexpr ImU32 DEBUG_ARROW_COLOR = IM_COL32(255, 220, 60, 255);		//境目：今の値から境目までの矢印（黄）
	constexpr ImU32 DEBUG_NEAREST_COLOR = IM_COL32(255, 220, 60, 255);		//境目：一番切り替わりに近い条件の枠（黄）
	constexpr ImU32 DEBUG_WINNER_COLOR = IM_COL32(255, 210, 80, 255);		//選ばれている行動の強調色（金）
	constexpr ImU32 DEBUG_DIM_TEXT_COLOR = IM_COL32(150, 150, 150, 255);	//選ばれていない行動の文字の色

	//色の透明度だけを変える（選ばれていない行動を薄く描くために使う）
	ImU32 FadeColor(ImU32 color, float alpha)
	{
		ImVec4 color_vec = ImGui::ColorConvertU32ToFloat4(color);
		color_vec.w *= alpha;
		return ImGui::ColorConvertFloat4ToU32(color_vec);
	}

	//直前の項目の右に「(?)」を出し、マウスを乗せると説明を表示する
	//（画面に常に出す文字を減らすため、説明はここに隠す）
	void DrawHelpMarker(const char* text)
	{
		ImGui::SameLine();
		ImGui::TextDisabled("(?)");
		if (ImGui::IsItemHovered())
		{
			ImGui::BeginTooltip();
			ImGui::PushTextWrapPos(ImGui::GetFontSize() * 25.0f);
			ImGui::TextUnformatted(text);
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
	}
}

//コンストラクタ
UtilityAIComponent::UtilityAIComponent()
{
	SetComponentName(u8"ユーティリティAI");
	Initialize();
}

//デストラクタ
UtilityAIComponent::~UtilityAIComponent() = default;

//初期化処理
void UtilityAIComponent::Initialize()
{
	Component::Initialize();

	time_spent_thinking = 5.0f;
	current_action_id = 0;
	hash_id_list = {};
	select_action_function = {};
	utility_settings = {};
	utility_action_map = {};

	//デバッグ用の履歴を空にする
	debug_score_history.clear();
	debug_selected_history.Clear();
}

//更新処理
void UtilityAIComponent::Update(float elapsed_time)
{
	BS_PROFILE_FUNCTION();

	//更新時間の確認
	if (time_spent_thinking > 0.0f)
	{
		time_spent_thinking -= elapsed_time;
		return;
	}
	else time_spent_thinking = utility_settings.evaluate_interval;

	//状況の数値化
	float highest_score = -1.0f;
	size_t highest_action_id = 0;
	for (auto& [id, action] : utility_action_map)
	{
		float required_score = 1.0f;
		for (int i = 0; i < action.required_conditions.size(); ++i)
		{
			action.required_conditions[i].latest_score = action.required_conditions[i].evaluation_funtion();
			action.required_conditions[i].latest_score = std::clamp(action.required_conditions[i].latest_score, 0.0f, 1.0f);
			if (required_score <= 0.0f)continue;
			required_score *= action.required_conditions[i].latest_score;
		}

		float bonus_score = 0.0f;
		for (int i = 0; i < action.bonus_conditions.size(); i++)
		{
			action.bonus_conditions[i].latest_score = action.bonus_conditions[i].evaluation_funtion();
			action.bonus_conditions[i].latest_score = std::clamp(action.bonus_conditions[i].latest_score, 0.0f, 1.0f);
			bonus_score += action.bonus_conditions[i].latest_score;
		}

		//維持ボーナスは「評価した時点で現在の行動だったもの」にだけ付く
		const float inertia_score = (id == current_action_id) ? utility_settings.inertia_bonus : 0.0f;

		//デバッグ表示用に内訳を保存（評価後に行動が切り替わっても、どこに何点付いたかを残すため）
		action.latest_required_score = required_score;
		action.latest_bonus_score = bonus_score;
		action.latest_inertia_score = inertia_score;

		action.latest_score = required_score * (1.0f + bonus_score + inertia_score) * action.weight;
		if (highest_score < action.latest_score)
		{
			highest_score = action.latest_score;
			highest_action_id = action.action_id;
		}
	}

	//条件判定
	if (highest_action_id == 0)
	{
		RecordDebugHistory();	//行動が選ばれなかった時点も履歴に残す
		return;
	}
	bool is_changed = (current_action_id != highest_action_id);
	current_action_id = highest_action_id;
	RecordDebugHistory();		//選ばれた行動が決まった後に記録する
	if (select_action_function && (!utility_settings.notify_on_change_only || is_changed))select_action_function(current_action_id);
}

//Gui処理
void UtilityAIComponent::RenderGui()
{
	BS_PROFILE_FUNCTION();

	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Indent();

		ImGui::Text(u8"現在の行動:%s (ID:%zu)",GetCurrentActionName().c_str(), current_action_id);
		ImGui::Text(u8"思考タイマー:");
		ImGui::SameLine();
		float ratio = (utility_settings.evaluate_interval > 0.0f) ? 1.0f - (time_spent_thinking / utility_settings.evaluate_interval) : 1.0f;
		ImGui::ProgressBar(ratio, ImVec2(150.0f, 0.0f));
		ImGui::SameLine();
		if (ImGui::Button(u8"今すぐ思考"))time_spent_thinking = 0.0f;
		ImGui::DragFloat(u8"更新間隔", &utility_settings.evaluate_interval);
		ImGui::DragFloat(u8"維持ボーナス", &utility_settings.inertia_bonus);
		ImGui::Checkbox(u8"変化時のみ通知", &utility_settings.notify_on_change_only);

		if (ImGui::TreeNode(u8"行動リスト"))
		{
			for (int i = 0; i < hash_id_list.size(); ++i)
			{
				auto found = utility_action_map.find(hash_id_list[i]);
				if (found == utility_action_map.end())
				{
					ImGui::Text(u8"辞書に存在しないハッシュ値です(ハッシュ値:%zu)", hash_id_list[i]);
					continue;
				}
				if (ImGui::TreeNode(found->second.action_name.c_str()))
				{
					ImGui::PushID(i);
					ImGui::DragFloat(u8"重み", &found->second.weight);
					ImGui::Text(u8"スコア:%.2f", found->second.latest_score);
					for (int l = 0; l < found->second.required_conditions.size(); ++l)
					{
						ImGui::Text(u8"【必須条件】%s : %f", found->second.required_conditions[l].condition_name.c_str(), found->second.required_conditions[l].latest_score);
					}
					for (int l = 0; l < found->second.bonus_conditions.size(); ++l)
					{
						ImGui::Text(u8"【加点条件】%s : %f", found->second.bonus_conditions[l].condition_name.c_str(), found->second.bonus_conditions[l].latest_score);
					}
					ImGui::PopID();
					ImGui::TreePop();
				}
			}
			ImGui::TreePop();
			//----- デバッグ表示 -----
			if (ImGui::TreeNode(u8"判断の内訳（なぜ選んだか）"))
			{
				RenderDebugBreakdown();
				ImGui::TreePop();
			}
			if (ImGui::TreeNode(u8"切り替わりの境目（いつ変わるか）"))
			{
				RenderDebugThreshold();
				ImGui::TreePop();
			}
			if (ImGui::TreeNode(u8"スコアの履歴（どう変わってきたか）"))
			{
				RenderDebugHistory();
				ImGui::TreePop();
			}
		}
		ImGui::Unindent();
	}
}

//JSON保存用変数登録
void UtilityAIComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"更新時間", &utility_settings.evaluate_interval, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"維持ボーナス", &utility_settings.inertia_bonus, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"変化フラグ", &utility_settings.notify_on_change_only, SerializeTarget::Detail);
}

//インスペクター項目登録
void UtilityAIComponent::SetupInspector(GuiInspector* inspector)
{
	Component::SetupInspector(inspector);
}

//行動の登録
size_t UtilityAIComponent::RegisterAction(const std::string& action_name)
{
	//ハッシュ化
	size_t action_hash = std::hash<std::string>{}(action_name);

	//重複チェック
	auto found = utility_action_map.find(action_hash);
	if (found == utility_action_map.end())
	{
		//コンテナへの登録
		hash_id_list.push_back(action_hash);
		UtilityAction new_action = {};
		new_action.action_id = action_hash;
		new_action.action_name = action_name;
		utility_action_map[action_hash] = new_action;

		//デバッグ用：この行動のスコア履歴を確保（RingBuffer は大きさを渡さないと作れないので try_emplace を使う）
		debug_score_history.try_emplace(action_hash, DEBUG_HISTORY_CAPACITY);
	}
	else
	{
		LOG_WARNING({ u8"検索" }, u8"登録しようとしたハッシュ値が重複しています(ハッシュ値:%zu,行動名:%s)", action_hash, action_name.c_str());
	}
	return action_hash;
}

//必須条件の追加
void UtilityAIComponent::AddRequirements(size_t action_id, std::string condition_name, const std::function<float()>& evaluation_function)
{
	//重複チェック
	auto found = utility_action_map.find(action_id);
	if (found == utility_action_map.end())
	{
		LOG_WARNING({ u8"検索" }, u8"存在しないハッシュ値を引数に入れています(ハッシュ値:%zu)", action_id);
		return;
	}
	UtilityCondition new_condition = {};
	new_condition.condition_name = condition_name;
	new_condition.evaluation_funtion = evaluation_function;
	new_condition.latest_score = evaluation_function();

	found->second.required_conditions.push_back(new_condition);
}

//ボーナス条件の追加
void UtilityAIComponent::AddBonus(size_t action_id, std::string condition_name, const std::function<float()>& evaluation_function)
{
	//重複チェック
	auto found = utility_action_map.find(action_id);
	if (found == utility_action_map.end())
	{
		LOG_WARNING({ u8"検索" }, u8"存在しないハッシュ値を引数に入れています(ハッシュ値:%zu)", action_id);
		return;
	}
	UtilityCondition new_condition = {};
	new_condition.condition_name = condition_name;
	new_condition.evaluation_funtion = evaluation_function;
	new_condition.latest_score = evaluation_function();

	found->second.bonus_conditions.push_back(new_condition);
}

//候補の全削除
void UtilityAIComponent::Clear()
{
	utility_action_map.clear();
	hash_id_list.clear();
	current_action_id = 0;

	//デバッグ用の履歴も消す
	debug_score_history.clear();
	debug_selected_history.Clear();
}

//コールバック関数の登録
void UtilityAIComponent::RegisterCallback(const std::function<void(size_t)>& callback_function)
{
	select_action_function = callback_function;
}

//行動の重み設定
void UtilityAIComponent::SetWeight(size_t action_id, float weight)
{
	//対象の行動IDを検索
	auto found = utility_action_map.find(action_id);
	if (found == utility_action_map.end())
	{
		LOG_WARNING({ u8"検索" }, u8"重み設定対象のハッシュ値が存在しません(ハッシュ値:%zu)", action_id);
		return;
	}

	//重みの反映
	found->second.weight = weight;
}

//判断の決め手となった条件名の取得（デバッグ表示や、頭上の表示に使う）
std::string UtilityAIComponent::GetDecisionReason() const
{
	auto found = utility_action_map.find(current_action_id);
	if (found == utility_action_map.end())return u8"未選択";
	const UtilityAction& action = found->second;

	//同じ行動のボーナス条件は、どれも「必須の積×重み」が掛かるので、
	//ボーナスの値が一番大きい条件が、加点への貢献も一番大きい
	const UtilityCondition* top_bonus = nullptr;
	for (const UtilityCondition& condition : action.bonus_conditions)
	{
		if (!top_bonus || condition.latest_score > top_bonus->latest_score)top_bonus = &condition;
	}
	if (top_bonus && top_bonus->latest_score > 0.0f)return top_bonus->condition_name;

	//加点が1つも無い場合は、必須条件の中で値が一番高いものを決め手とする
	const UtilityCondition* top_required = nullptr;
	for (const UtilityCondition& condition : action.required_conditions)
	{
		if (!top_required || condition.latest_score > top_required->latest_score)top_required = &condition;
	}
	if (top_required)return top_required->condition_name;

	return u8"なし";
}

//スコア履歴の記録（評価のたびに1回呼ぶ）
void UtilityAIComponent::RecordDebugHistory()
{
	//全行動の最新スコアを、それぞれの履歴の末尾に追加する（満杯なら一番古いものが上書きされる）
	for (const auto& [id, action] : utility_action_map)
	{
		auto history = debug_score_history.find(id);
		if (history == debug_score_history.end())
		{
			//登録時に確保できていなかった場合の保険
			history = debug_score_history.try_emplace(id, DEBUG_HISTORY_CAPACITY).first;
		}
		history->second.Add(action.latest_score);
	}

	//この時点で選ばれていた行動も記録する
	debug_selected_history.Add(current_action_id);
}

//判断の内訳の描画（A：なぜ選んだか）
void UtilityAIComponent::RenderDebugBreakdown()
{
	DrawHelpMarker(u8"帯の長さ ＝ スコア\n灰青：基礎（必須条件×重み）\n色付き：ボーナス条件\n黄：維持ボーナス\n金の枠：選ばれている行動\n\n帯にマウスを乗せると詳しい値を表示");

	//全行動の最高スコアを、帯の右端の基準にする
	float max_score = 0.01f;
	for (const auto& [id, action] : utility_action_map)max_score = (std::max)(max_score, action.latest_score);

	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	const float font_size = ImGui::GetFontSize();
	const float label_width = font_size * 5.0f;		//行動名の欄（全角5文字ぶん）
	const float score_width = font_size * 3.0f;		//右端のスコアの欄
	const float bar_height = font_size * 1.6f;		//帯の高さ（文字より太くして目立たせる）
	const float full_width = (std::max)(ImGui::GetContentRegionAvail().x, label_width + score_width + 50.0f);
	const float bar_width = full_width - label_width - score_width;

	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		const UtilityAction& action = found->second;
		const bool is_current = (action.action_id == current_action_id);
		const float alpha = is_current ? 1.0f : 0.45f;	//選ばれていない行動は薄くして、選ばれた行動を目立たせる
		const ImU32 text_color = is_current ? DEBUG_WINNER_COLOR : DEBUG_DIM_TEXT_COLOR;

		ImGui::PushID(i);
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		const float text_y = origin.y + (bar_height - font_size) * 0.5f;	//文字を帯の縦の中央にそろえる

		//左：行動名
		draw_list->AddText(ImVec2(origin.x, text_y), text_color, action.action_name.c_str());

		//中央：帯（基礎 → 各ボーナス → 維持ボーナス の順に左から積み上げる）
		const ImVec2 bar_min(origin.x + label_width, origin.y);
		const ImVec2 bar_max(bar_min.x + bar_width, origin.y + bar_height);
		draw_list->AddRectFilled(bar_min, bar_max, DEBUG_BACKGROUND_COLOR);

		const float base_unit = action.latest_required_score * action.weight;	//ボーナス1点あたりのスコア
		float cursor_x = bar_min.x;
		auto draw_segment = [&](float value, ImU32 color)
			{
				const float width = (value / max_score) * bar_width;
				if (width <= 0.0f)return;
				draw_list->AddRectFilled(ImVec2(cursor_x, bar_min.y), ImVec2(cursor_x + width, bar_max.y), FadeColor(color, alpha));
				cursor_x += width;
			};
		draw_segment(base_unit, DEBUG_BASE_COLOR);
		for (int b = 0; b < action.bonus_conditions.size(); ++b)
		{
			draw_segment(base_unit * action.bonus_conditions[b].latest_score, DEBUG_BONUS_COLORS[b % DEBUG_BONUS_COLOR_COUNT]);
		}
		draw_segment(base_unit * action.latest_inertia_score, DEBUG_INERTIA_COLOR);

		//選ばれている行動は金の枠で囲む
		if (is_current)
		{
			draw_list->AddRect(ImVec2(bar_min.x - 1.0f, bar_min.y - 1.0f), ImVec2(bar_max.x + 1.0f, bar_max.y + 1.0f), DEBUG_WINNER_COLOR, 0.0f, 0, 2.0f);
		}

		//右：スコアの数字
		char score_text[16] = {};
		snprintf(score_text, sizeof(score_text), "%.2f", action.latest_score);
		draw_list->AddText(ImVec2(bar_max.x + font_size * 0.4f, text_y), text_color, score_text);

		//行全体をマウス判定の領域として確保（ここにマウスを乗せると詳細を表示）
		ImGui::InvisibleButton("##row", ImVec2(full_width, bar_height));
		if (ImGui::IsItemHovered())
		{
			ImGui::BeginTooltip();
			ImGui::Text(u8"必須 %.2f × (1 + 加点 %.2f + 維持 %.2f) × 重み %.2f",
				action.latest_required_score, action.latest_bonus_score, action.latest_inertia_score, action.weight);
			ImGui::Separator();
			for (const UtilityCondition& condition : action.required_conditions)
			{
				ImGui::Text(u8"必須 %s : %.2f", condition.condition_name.c_str(), condition.latest_score);
			}
			for (int b = 0; b < action.bonus_conditions.size(); ++b)
			{
				const UtilityCondition& condition = action.bonus_conditions[b];
				ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(DEBUG_BONUS_COLORS[b % DEBUG_BONUS_COLOR_COUNT]),
					u8"加点 %s : %.2f (+%.2f)", condition.condition_name.c_str(), condition.latest_score, base_unit * condition.latest_score);
			}
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(DEBUG_INERTIA_COLOR), u8"維持 : %.2f (+%.2f)", action.latest_inertia_score, base_unit * action.latest_inertia_score);
			ImGui::EndTooltip();
		}

		ImGui::PopID();
		ImGui::Dummy(ImVec2(0.0f, font_size * 0.2f));	//行と行の間を少し空ける
	}

	//一番伝えたい「決め手」だけを、金色で1行に出す
	auto current = utility_action_map.find(current_action_id);
	if (current == utility_action_map.end())return;
	const float margin = current->second.latest_score - GetBestScoreExcept(current_action_id);
	ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(DEBUG_WINNER_COLOR), u8"決め手：%s", GetDecisionReason().c_str());
	ImGui::SameLine();
	ImGui::TextDisabled(u8"差 %.2f", margin);
}

//切り替わりの境目の描画（B：いつ変わるか）
void UtilityAIComponent::RenderDebugThreshold()
{
	DrawHelpMarker(u8"赤：値がここに入ると行動が切り替わる\n緑：今の行動が続く\n灰：選ばれないまま\n\n白の三角：今の値\n赤の線：切り替わる値\n黄の矢印：境目までの距離\n黄の枠：一番切り替わりに近い条件\n\n注意：条件を1つだけ動かした場合の目安です");

	//1行ぶんの情報
	struct ThresholdRow
	{
		int action_index;			//どの行動の条件か（見出しを出すために使う）
		const char* condition_name;	//条件名
		float value;				//今の値（0〜1）
		float threshold;			//切り替わる値
		bool has_threshold;			//計算できたか（他の必須条件が0だと計算できない）
		bool is_current;			//その行動が今選ばれているか
		bool is_reachable;			//0〜1の範囲で実際に切り替わりうるか
	};

	//----- 1. 全部の行を計算する -----
	//（デバッグ表示が開いているときだけ動くので、毎フレームの確保は許容している）
	std::vector<ThresholdRow> rows;
	const float top_score = GetBestScoreExcept(0);	//ID 0 の行動は無いので、全行動の最高スコアになる

	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		const UtilityAction& action = found->second;
		const bool is_current = (action.action_id == current_action_id);

		//比べる相手：選ばれている行動なら「2位」、選ばれていない行動なら「1位」
		const float rival_score = is_current ? GetBestScoreExcept(action.action_id) : top_score;

		//境目が 0〜1 の中にあるか（選ばれている行動は「下がると負ける」、選ばれていない行動は「上がると勝つ」）
		auto is_reachable = [&](float threshold, bool has_threshold)
			{
				if (!has_threshold)return false;
				return is_current ? (threshold > 0.0f) : (threshold > 0.0f && threshold <= 1.0f);
			};

		//必須条件：スコアはこの条件について直線なので、相手と同点になる値を割り算で求められる
		for (int r = 0; r < action.required_conditions.size(); ++r)
		{
			float other_product = 1.0f;
			for (int o = 0; o < action.required_conditions.size(); ++o)
			{
				if (o != r)other_product *= action.required_conditions[o].latest_score;
			}
			const float slope = action.weight * other_product * (1.0f + action.latest_bonus_score + action.latest_inertia_score);
			const bool has_threshold = (slope > 0.0f);
			const float threshold = has_threshold ? rival_score / slope : 0.0f;
			rows.push_back({ i, action.required_conditions[r].condition_name.c_str(), action.required_conditions[r].latest_score,
				threshold, has_threshold, is_current, is_reachable(threshold, has_threshold) });
		}

		//ボーナス条件：相手と同点になる値は「相手÷(重み×必須の積) − 1 − 他の加点 − 維持」
		const float base_unit = action.weight * action.latest_required_score;
		for (int b = 0; b < action.bonus_conditions.size(); ++b)
		{
			const float value = action.bonus_conditions[b].latest_score;
			const float other_bonus = action.latest_bonus_score - value;
			const bool has_threshold = (base_unit > 0.0f);
			const float threshold = has_threshold ? (rival_score / base_unit) - 1.0f - other_bonus - action.latest_inertia_score : 0.0f;
			rows.push_back({ i, action.bonus_conditions[b].condition_name.c_str(), value,
				threshold, has_threshold, is_current, is_reachable(threshold, has_threshold) });
		}
	}

	//----- 2. 一番切り替わりに近い行を探す -----
	int nearest_index = -1;
	float nearest_distance = FLT_MAX;
	for (int i = 0; i < rows.size(); ++i)
	{
		if (!rows[i].is_reachable)continue;
		const float distance = std::fabs(std::clamp(rows[i].threshold, 0.0f, 1.0f) - rows[i].value);
		if (distance < nearest_distance)
		{
			nearest_distance = distance;
			nearest_index = i;
		}
	}

	//----- 3. 描く -----
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	const float font_size = ImGui::GetFontSize();
	const float label_width = font_size * 6.0f;		//条件名の欄
	const float number_width = font_size * 3.0f;	//右端の距離の数字の欄
	const float gauge_height = font_size * 1.4f;	//目盛りの高さ（太くして目立たせる）
	const float marker_size = font_size * 0.45f;	//今の値を示す三角の大きさ
	const float full_width = (std::max)(ImGui::GetContentRegionAvail().x, label_width + number_width + 50.0f);
	const float gauge_width = full_width - label_width - number_width;

	int previous_action_index = -1;
	for (int i = 0; i < rows.size(); ++i)
	{
		const ThresholdRow& row = rows[i];

		//行動が変わったら見出しを1行だけ出す（選ばれている行動は金色）
		if (row.action_index != previous_action_index)
		{
			previous_action_index = row.action_index;
			auto found = utility_action_map.find(hash_id_list[row.action_index]);
			if (found != utility_action_map.end())
			{
				ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(row.is_current ? DEBUG_WINNER_COLOR : DEBUG_DIM_TEXT_COLOR), "%s", found->second.action_name.c_str());
			}
		}

		ImGui::PushID(i);
		//三角の分だけ上を空けて描く
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		const float row_height = gauge_height + marker_size;
		const ImVec2 gauge_min(origin.x + label_width, origin.y + marker_size);
		const ImVec2 gauge_max(gauge_min.x + gauge_width, gauge_min.y + gauge_height);
		const float text_y = gauge_min.y + (gauge_height - font_size) * 0.5f;

		//左：条件名
		draw_list->AddText(ImVec2(origin.x + font_size, text_y), IM_COL32(220, 220, 220, 255), row.condition_name);

		//目盛りの塗り分け：境目より左と右で「続く範囲」と「切り替わる範囲」を色分けする
		const float threshold_x = gauge_min.x + std::clamp(row.threshold, 0.0f, 1.0f) * gauge_width;
		if (!row.has_threshold)
		{
			draw_list->AddRectFilled(gauge_min, gauge_max, DEBUG_STAY_ZONE_COLOR);	//この条件だけでは切り替わらない
		}
		else if (row.is_current)
		{
			//選ばれている行動：境目より下がると負ける（左が赤、右が緑）
			draw_list->AddRectFilled(gauge_min, ImVec2(threshold_x, gauge_max.y), DEBUG_SWITCH_ZONE_COLOR);
			draw_list->AddRectFilled(ImVec2(threshold_x, gauge_min.y), gauge_max, DEBUG_KEEP_ZONE_COLOR);
		}
		else
		{
			//選ばれていない行動：境目より上がると勝つ（左が灰、右が赤）
			draw_list->AddRectFilled(gauge_min, ImVec2(threshold_x, gauge_max.y), DEBUG_STAY_ZONE_COLOR);
			draw_list->AddRectFilled(ImVec2(threshold_x, gauge_min.y), gauge_max, DEBUG_SWITCH_ZONE_COLOR);
		}

		const float value_x = gauge_min.x + std::clamp(row.value, 0.0f, 1.0f) * gauge_width;
		const float middle_y = (gauge_min.y + gauge_max.y) * 0.5f;

		if (row.is_reachable)
		{
			//境目の線（目盛りから少しはみ出させて目立たせる）
			draw_list->AddLine(ImVec2(threshold_x, gauge_min.y - 3.0f), ImVec2(threshold_x, gauge_max.y + 3.0f), DEBUG_THRESHOLD_COLOR, 3.0f);

			//今の値 → 境目 の矢印（あとどれだけ動くと切り替わるか）
			const float direction = (threshold_x >= value_x) ? 1.0f : -1.0f;
			draw_list->AddLine(ImVec2(value_x, middle_y), ImVec2(threshold_x - direction * marker_size, middle_y), DEBUG_ARROW_COLOR, 2.0f);
			draw_list->AddTriangleFilled(
				ImVec2(threshold_x, middle_y),
				ImVec2(threshold_x - direction * marker_size, middle_y - marker_size * 0.6f),
				ImVec2(threshold_x - direction * marker_size, middle_y + marker_size * 0.6f),
				DEBUG_ARROW_COLOR);
		}

		//今の値：目盛りの上の白い三角と、白い縦線
		draw_list->AddTriangleFilled(
			ImVec2(value_x - marker_size * 0.6f, gauge_min.y - marker_size),
			ImVec2(value_x + marker_size * 0.6f, gauge_min.y - marker_size),
			ImVec2(value_x, gauge_min.y),
			DEBUG_CURRENT_COLOR);
		draw_list->AddLine(ImVec2(value_x, gauge_min.y), ImVec2(value_x, gauge_max.y), DEBUG_CURRENT_COLOR, 2.0f);

		//一番切り替わりに近い条件は、黄色の太い枠で囲む
		if (i == nearest_index)
		{
			draw_list->AddRect(ImVec2(gauge_min.x - 3.0f, gauge_min.y - 3.0f), ImVec2(gauge_max.x + 3.0f, gauge_max.y + 3.0f), DEBUG_NEAREST_COLOR, 0.0f, 0, 3.0f);
		}

		//右：境目までの距離（符号付き。届かない場合は「--」）
		char distance_text[16] = {};
		if (row.is_reachable)snprintf(distance_text, sizeof(distance_text), "%+.2f", std::clamp(row.threshold, 0.0f, 1.0f) - row.value);
		else snprintf(distance_text, sizeof(distance_text), "--");
		draw_list->AddText(ImVec2(gauge_max.x + font_size * 0.4f, text_y), (i == nearest_index) ? DEBUG_NEAREST_COLOR : IM_COL32(200, 200, 200, 255), distance_text);

		//行全体をマウス判定の領域として確保（ここにマウスを乗せると数値を表示）
		ImGui::InvisibleButton("##row", ImVec2(full_width, row_height));
		if (ImGui::IsItemHovered())
		{
			ImGui::BeginTooltip();
			ImGui::Text(u8"今の値 %.2f", row.value);
			if (!row.has_threshold)ImGui::Text(u8"この条件だけでは切り替わらない（他の必須条件が0）");
			else if (!row.is_reachable)ImGui::Text(u8"0〜1 の範囲では切り替わらない（境目 %.2f）", row.threshold);
			else if (row.is_current)ImGui::Text(u8"%.2f を下回ると切り替わる", row.threshold);
			else ImGui::Text(u8"%.2f を上回ると切り替わる", row.threshold);
			ImGui::EndTooltip();
		}

		ImGui::PopID();
		ImGui::Dummy(ImVec2(0.0f, font_size * 0.15f));	//行と行の間を少し空ける
	}
}

//スコア履歴の描画（C：どう変わってきたか）
void UtilityAIComponent::RenderDebugHistory()
{
	DrawHelpMarker(u8"線：行動ごとのスコア\n縦の帯：行動が切り替わった時点（帯の色 ＝ 切り替わった先の行動）\n右端の点：最新の値\n\nグラフにマウスを乗せると、その時点の値を表示\n横1目盛り ＝ 更新間隔");

	const size_t selected_count = debug_selected_history.Size();
	if (selected_count < 2)
	{
		ImGui::TextDisabled(u8"記録中…");
		return;
	}

	//行動IDから、色を決めるための登録順の番号を求める
	auto get_color_index = [&](size_t action_id)
		{
			for (int i = 0; i < hash_id_list.size(); ++i)
			{
				if (hash_id_list[i] == action_id)return i;
			}
			return -1;
		};

	//縦軸の最大値：全行動の記録の中で最も高いスコア
	float max_score = 0.01f;
	for (auto& [id, history] : debug_score_history)
	{
		for (size_t s = 0; s < history.Size(); ++s)max_score = (std::max)(max_score, history.At(s));
	}

	//グラフの領域（高さを大きめにとって見やすくする）
	const float font_size = ImGui::GetFontSize();
	const ImVec2 size((std::max)(ImGui::GetContentRegionAvail().x, 100.0f), font_size * 9.0f);
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	draw_list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), DEBUG_BACKGROUND_COLOR);

	//記録の位置（slot）と画面の位置の変換
	//slot は右端が DEBUG_HISTORY_CAPACITY − 1。件数 n の履歴の s 番目（0が最古）は slot ＝ 容量 − n ＋ s
	const float step_x = size.x / static_cast<float>(DEBUG_HISTORY_CAPACITY - 1);
	auto to_slot = [](size_t count, size_t s)
		{
			return DEBUG_HISTORY_CAPACITY - count + s;
		};
	auto to_screen = [&](size_t slot, float score)
		{
			const float x = origin.x + static_cast<float>(slot) * step_x;
			const float y = origin.y + size.y - (std::clamp(score, 0.0f, max_score) / max_score) * size.y;
			return ImVec2(x, y);
		};

	//切り替わった時点：切り替わった先の行動の色で、薄い縦帯を描く
	const float band_width = (std::max)(step_x, 3.0f);
	for (size_t s = 1; s < selected_count; ++s)
	{
		const size_t now_id = debug_selected_history.At(s);
		if (debug_selected_history.At(s - 1) == now_id)continue;
		const int color_index = get_color_index(now_id);
		const ImU32 color = (color_index >= 0) ? FadeColor(DEBUG_LINE_COLORS[color_index % DEBUG_LINE_COLOR_COUNT], 0.35f) : IM_COL32(160, 160, 160, 90);
		const float x = to_screen(to_slot(selected_count, s), 0.0f).x;
		draw_list->AddRectFilled(ImVec2(x - band_width * 0.5f, origin.y), ImVec2(x + band_width * 0.5f, origin.y + size.y), color);
	}

	//行動ごとのスコアの折れ線（太めの線）と、最新の値の点
	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto history = debug_score_history.find(hash_id_list[i]);
		if (history == debug_score_history.end())continue;
		RingBuffer<float>& scores = history->second;
		const size_t count = scores.Size();
		if (count == 0)continue;
		const ImU32 color = DEBUG_LINE_COLORS[i % DEBUG_LINE_COLOR_COUNT];
		for (size_t s = 1; s < count; ++s)
		{
			draw_list->AddLine(to_screen(to_slot(count, s - 1), scores.At(s - 1)), to_screen(to_slot(count, s), scores.At(s)), color, 2.5f);
		}
		draw_list->AddCircleFilled(to_screen(to_slot(count, count - 1), scores.At(count - 1)), 4.0f, color);
	}

	//グラフ全体をマウス判定の領域として確保
	ImGui::InvisibleButton("##graph", size);
	if (ImGui::IsItemHovered())
	{
		//マウスの横位置から、一番近い記録の位置（slot）を求める
		const float mouse_x = ImGui::GetIO().MousePos.x;
		const size_t slot = static_cast<size_t>(std::clamp((mouse_x - origin.x) / step_x + 0.5f, 0.0f, static_cast<float>(DEBUG_HISTORY_CAPACITY - 1)));

		//その位置に白い縦線
		const float x = origin.x + static_cast<float>(slot) * step_x;
		draw_list->AddLine(ImVec2(x, origin.y), ImVec2(x, origin.y + size.y), IM_COL32(255, 255, 255, 120), 1.0f);

		//その時点の各行動のスコアを表示（記録が無い位置なら何も出さない）
		bool has_value = false;
		for (int i = 0; i < hash_id_list.size(); ++i)
		{
			auto history = debug_score_history.find(hash_id_list[i]);
			auto action = utility_action_map.find(hash_id_list[i]);
			if (history == debug_score_history.end() || action == utility_action_map.end())continue;
			const size_t count = history->second.Size();
			if (slot + count < DEBUG_HISTORY_CAPACITY)continue;	//この位置にはまだ記録が無い
			const size_t s = slot + count - DEBUG_HISTORY_CAPACITY;
			if (!has_value)
			{
				ImGui::BeginTooltip();
				has_value = true;
			}
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(DEBUG_LINE_COLORS[i % DEBUG_LINE_COLOR_COUNT]), "%s %.2f", action->second.action_name.c_str(), history->second.At(s));
		}
		if (has_value)ImGui::EndTooltip();
	}

	//凡例：色と行動名だけを1行に並べる
	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		if (i > 0)ImGui::SameLine();
		ImGui::PushID(i);
		ImGui::ColorButton("##legend", ImGui::ColorConvertU32ToFloat4(DEBUG_LINE_COLORS[i % DEBUG_LINE_COLOR_COUNT]), ImGuiColorEditFlags_NoTooltip, ImVec2(10.0f, 10.0f));
		ImGui::PopID();
		ImGui::SameLine();
		ImGui::Text("%s", found->second.action_name.c_str());
	}
}

//指定した行動以外の中で最も高いスコアを取得
float UtilityAIComponent::GetBestScoreExcept(size_t action_id) const
{
	float best_score = 0.0f;
	for (const auto& [id, action] : utility_action_map)
	{
		if (id == action_id)continue;
		best_score = (std::max)(best_score, action.latest_score);
	}
	return best_score;
}

//設計情報の設定
void UtilityAIComponent::SetUtilitySettings(const UtilitySettings& settings)
{
	utility_settings = settings;
}

//設定情報の取得
UtilitySettings UtilityAIComponent::GetUtilitySettings() const
{
	return utility_settings;
}

//現在の行動名の取得
std::string UtilityAIComponent::GetCurrentActionName() const
{
	if (current_action_id == 0)return u8"未選択";
	auto found = utility_action_map.find(current_action_id);
	if (found == utility_action_map.end())
	{
		LOG_WARNING({ u8"検索" }, u8"現在の行動名が取得できませんでした(ハッシュ値:%zu)", current_action_id);
		return "";
	}
	return found->second.action_name;
}

//現在の行動IDの取得
size_t UtilityAIComponent::GetCurrentActionId() const
{
	return current_action_id;
}