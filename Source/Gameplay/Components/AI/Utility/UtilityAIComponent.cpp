#include "UtilityAIComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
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
	//全行動の最高スコアを、帯の長さの基準（帯の右端）にする
	float max_score = 0.01f;
	for (const auto& [id, action] : utility_action_map)max_score = (std::max)(max_score, action.latest_score);

	const float bar_width = (std::max)(ImGui::GetContentRegionAvail().x - 10.0f, 50.0f);
	const float bar_height = 14.0f;
	ImDrawList* draw_list = ImGui::GetWindowDrawList();

	ImGui::TextWrapped(u8"帯の長さ ＝ スコア。灰青が基礎（必須条件×重み）、色付きがボーナス、黄色が維持ボーナス。");

	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		const UtilityAction& action = found->second;
		const bool is_current = (action.action_id == current_action_id);

		ImGui::PushID(i);

		//見出し：選ばれている行動は色を変えて目立たせる
		const ImVec4 title_color = is_current ? ImVec4(1.0f, 0.85f, 0.3f, 1.0f) : ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
		ImGui::TextColored(title_color, u8"%s%s  スコア %.2f", is_current ? u8"[選択中] " : u8"", action.action_name.c_str(), action.latest_score);

		//計算式：スコア ＝ 必須の積 × (1 ＋ 加点 ＋ 維持) × 重み
		ImGui::Text(u8"  必須 %.2f × (1 + 加点 %.2f + 維持 %.2f) × 重み %.2f",
			action.latest_required_score, action.latest_bonus_score, action.latest_inertia_score, action.weight);

		//ボーナス1点あたりの価値（＝必須の積×重み）。基礎部分の長さにもなる
		const float base_unit = action.latest_required_score * action.weight;

		//帯の背景
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		draw_list->AddRectFilled(origin, ImVec2(origin.x + bar_width, origin.y + bar_height), DEBUG_BACKGROUND_COLOR);

		//区間を左から順に積み上げる
		float cursor_x = origin.x;
		auto draw_segment = [&](float value, ImU32 color)
			{
				const float width = (value / max_score) * bar_width;
				if (width <= 0.0f)return;
				draw_list->AddRectFilled(ImVec2(cursor_x, origin.y), ImVec2(cursor_x + width, origin.y + bar_height), color);
				cursor_x += width;
			};
		draw_segment(base_unit, DEBUG_BASE_COLOR);
		for (int b = 0; b < action.bonus_conditions.size(); ++b)
		{
			draw_segment(base_unit * action.bonus_conditions[b].latest_score, DEBUG_BONUS_COLORS[b % DEBUG_BONUS_COLOR_COUNT]);
		}
		draw_segment(base_unit * action.latest_inertia_score, DEBUG_INERTIA_COLOR);

		//描いた帯の分だけ領域を確保（これが無いと次の文字が帯に重なる）
		ImGui::Dummy(ImVec2(bar_width, bar_height));

		//帯にマウスを乗せると、条件ごとの値を表示
		if (ImGui::IsItemHovered())
		{
			ImGui::BeginTooltip();
			for (const UtilityCondition& condition : action.required_conditions)
			{
				ImGui::Text(u8"必須 %s : %.2f", condition.condition_name.c_str(), condition.latest_score);
			}
			for (const UtilityCondition& condition : action.bonus_conditions)
			{
				ImGui::Text(u8"加点 %s : %.2f  (スコア +%.2f)", condition.condition_name.c_str(), condition.latest_score, base_unit * condition.latest_score);
			}
			ImGui::Text(u8"維持 : %.2f  (スコア +%.2f)", action.latest_inertia_score, base_unit * action.latest_inertia_score);
			ImGui::EndTooltip();
		}

		//凡例：ボーナス条件ごとの色と、スコアへの加点量
		for (int b = 0; b < action.bonus_conditions.size(); ++b)
		{
			const ImVec4 legend_color = ImGui::ColorConvertU32ToFloat4(DEBUG_BONUS_COLORS[b % DEBUG_BONUS_COLOR_COUNT]);
			ImGui::PushID(b);
			ImGui::ColorButton(u8"##凡例", legend_color, ImGuiColorEditFlags_NoTooltip, ImVec2(10.0f, 10.0f));
			ImGui::PopID();
			ImGui::SameLine();
			ImGui::Text(u8"%s +%.2f", action.bonus_conditions[b].condition_name.c_str(), base_unit * action.bonus_conditions[b].latest_score);
			if (b + 1 < action.bonus_conditions.size())ImGui::SameLine();
		}

		ImGui::PopID();
		ImGui::Spacing();
	}

	//まとめ：決め手と、2位との差
	ImGui::Separator();
	auto current = utility_action_map.find(current_action_id);
	if (current == utility_action_map.end())
	{
		ImGui::Text(u8"行動はまだ選ばれていません");
		return;
	}
	const float margin = current->second.latest_score - GetBestScoreExcept(current_action_id);
	ImGui::Text(u8"決め手: %s", GetDecisionReason().c_str());
	ImGui::Text(u8"2位との差: %.2f（差が小さいほど、少しの変化で切り替わる）", margin);
}

//切り替わりの境目の描画（B：いつ変わるか）
void UtilityAIComponent::RenderDebugThreshold()
{
	ImGui::TextWrapped(u8"各条件を「他の条件は今のまま」で1つだけ動かしたとき、どの値で行動が切り替わるかを表示します。");
	ImGui::TextWrapped(u8"注意: 同じ情報から作った条件（例：攻める・退くの体力）は実際には一緒に動くので、目安として見てください。");
	ImGui::TextWrapped(u8"白い線 ＝ 今の値、赤い線 ＝ 切り替わる値");

	const float top_score = GetBestScoreExcept(0);	//ID 0 の行動は無いので、全行動の最高スコアになる
	const float gauge_width = 120.0f;
	const float gauge_height = 10.0f;
	ImDrawList* draw_list = ImGui::GetWindowDrawList();

	//0〜1 の目盛りに、今の値と境目を描く
	auto draw_gauge = [&](float value, float threshold, bool has_threshold)
		{
			const ImVec2 origin = ImGui::GetCursorScreenPos();
			draw_list->AddRectFilled(origin, ImVec2(origin.x + gauge_width, origin.y + gauge_height), DEBUG_BACKGROUND_COLOR);
			if (has_threshold)
			{
				const float threshold_x = origin.x + std::clamp(threshold, 0.0f, 1.0f) * gauge_width;
				draw_list->AddLine(ImVec2(threshold_x, origin.y - 2.0f), ImVec2(threshold_x, origin.y + gauge_height + 2.0f), DEBUG_THRESHOLD_COLOR, 2.0f);
			}
			const float value_x = origin.x + std::clamp(value, 0.0f, 1.0f) * gauge_width;
			draw_list->AddLine(ImVec2(value_x, origin.y - 2.0f), ImVec2(value_x, origin.y + gauge_height + 2.0f), DEBUG_CURRENT_COLOR, 2.0f);
			ImGui::Dummy(ImVec2(gauge_width, gauge_height));
		};

	//境目の値を、意味のある文章にする
	//is_current：その行動が今選ばれているか（選ばれている → 下がると負ける／選ばれていない → 上がると勝つ）
	auto describe = [](bool is_current, float threshold, bool has_threshold, char* buffer, size_t size)
		{
			if (!has_threshold)
			{
				snprintf(buffer, size, u8"この条件だけでは切り替わらない（他の必須条件が0）");
			}
			else if (is_current)
			{
				if (threshold <= 0.0f)snprintf(buffer, size, u8"0まで下がっても切り替わらない");
				else snprintf(buffer, size, u8"%.2f を下回ると切り替わる", threshold);
			}
			else
			{
				if (threshold > 1.0f)snprintf(buffer, size, u8"1まで上がっても届かない");
				else if (threshold <= 0.0f)snprintf(buffer, size, u8"他の条件だけで勝てる状態");
				else snprintf(buffer, size, u8"%.2f を上回ると切り替わる", threshold);
			}
		};

	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		const UtilityAction& action = found->second;
		const bool is_current = (action.action_id == current_action_id);

		//比べる相手：選ばれている行動なら「2位」、選ばれていない行動なら「1位」
		const float rival_score = is_current ? GetBestScoreExcept(action.action_id) : top_score;

		ImGui::PushID(i);
		ImGui::Text(u8"%s%s", is_current ? u8"[選択中] " : u8"", action.action_name.c_str());
		ImGui::Indent();

		char text[128] = {};

		//必須条件：スコア ＝ 重み × (他の必須の積) × (1＋加点＋維持) × この条件
		//          → この条件について直線なので、相手と同点になる値を割り算で求められる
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

			ImGui::PushID(r);
			draw_gauge(action.required_conditions[r].latest_score, threshold, has_threshold);
			ImGui::SameLine();
			describe(is_current, threshold, has_threshold, text, sizeof(text));
			ImGui::Text(u8"必須 %s %.2f : %s", action.required_conditions[r].condition_name.c_str(), action.required_conditions[r].latest_score, text);
			ImGui::PopID();
		}

		//ボーナス条件：スコア ＝ 重み × 必須の積 × (1＋他の加点＋維持＋この条件)
		//              → 相手と同点になる値は「相手÷(重み×必須の積) − 1 − 他の加点 − 維持」
		const float base_unit = action.weight * action.latest_required_score;
		for (int b = 0; b < action.bonus_conditions.size(); ++b)
		{
			const float value = action.bonus_conditions[b].latest_score;
			const float other_bonus = action.latest_bonus_score - value;
			const bool has_threshold = (base_unit > 0.0f);
			const float threshold = has_threshold ? (rival_score / base_unit) - 1.0f - other_bonus - action.latest_inertia_score : 0.0f;

			ImGui::PushID(100 + b);
			draw_gauge(value, threshold, has_threshold);
			ImGui::SameLine();
			describe(is_current, threshold, has_threshold, text, sizeof(text));
			ImGui::Text(u8"加点 %s %.2f : %s", action.bonus_conditions[b].condition_name.c_str(), value, text);
			ImGui::PopID();
		}

		ImGui::Unindent();
		ImGui::PopID();
		ImGui::Spacing();
	}
}

//スコア履歴の描画（C：どう変わってきたか）
void UtilityAIComponent::RenderDebugHistory()
{
	const size_t selected_count = debug_selected_history.Size();
	if (selected_count < 2)
	{
		ImGui::Text(u8"記録が2件以上たまると表示されます（評価のたびに1件）");
		return;
	}

	//縦軸の最大値：全行動の記録の中で最も高いスコア
	float max_score = 0.01f;
	for (auto& [id, history] : debug_score_history)
	{
		for (size_t s = 0; s < history.Size(); ++s)
		{
			max_score = (std::max)(max_score, history.At(s));
		}
	}

	//グラフの領域
	const ImVec2 size((std::max)(ImGui::GetContentRegionAvail().x - 10.0f, 100.0f), 120.0f);
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	draw_list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), DEBUG_BACKGROUND_COLOR);

	//「記録の位置（slot）」を画面上の位置に変換する
	//slot は右端が DEBUG_HISTORY_CAPACITY − 1。件数 n の履歴の s 番目（0が最古）は slot ＝ 容量 − n ＋ s
	//こうすると、件数が違う履歴どうしでも「一番新しい記録」が右端でそろう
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

	//行動が切り替わった時点に縦線を引く
	for (size_t s = 1; s < selected_count; ++s)
	{
		if (debug_selected_history.At(s - 1) == debug_selected_history.At(s))continue;
		const float x = to_screen(to_slot(selected_count, s), 0.0f).x;
		draw_list->AddLine(ImVec2(x, origin.y), ImVec2(x, origin.y + size.y), IM_COL32(160, 160, 160, 160), 1.0f);
	}

	//行動ごとのスコアの折れ線（登録順に色を割り当てる）
	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto history = debug_score_history.find(hash_id_list[i]);
		if (history == debug_score_history.end())continue;
		RingBuffer<float>& scores = history->second;
		const size_t count = scores.Size();
		const ImU32 color = DEBUG_LINE_COLORS[i % DEBUG_LINE_COLOR_COUNT];
		for (size_t s = 1; s < count; ++s)
		{
			const ImVec2 from = to_screen(to_slot(count, s - 1), scores.At(s - 1));
			const ImVec2 to = to_screen(to_slot(count, s), scores.At(s));
			draw_list->AddLine(from, to, color, 2.0f);
		}
	}
	ImGui::Dummy(size);

	//凡例と読み方
	for (int i = 0; i < hash_id_list.size(); ++i)
	{
		auto found = utility_action_map.find(hash_id_list[i]);
		if (found == utility_action_map.end())continue;
		ImGui::PushID(i);
		ImGui::ColorButton(u8"##凡例", ImGui::ColorConvertU32ToFloat4(DEBUG_LINE_COLORS[i % DEBUG_LINE_COLOR_COUNT]), ImGuiColorEditFlags_NoTooltip, ImVec2(10.0f, 10.0f));
		ImGui::PopID();
		ImGui::SameLine();
		ImGui::Text(u8"%s", found->second.action_name.c_str());
		if (i + 1 < hash_id_list.size())ImGui::SameLine();
	}
	ImGui::Text(u8"縦線 ＝ 行動が切り替わった時点 ／ 横1目盛り ＝ 更新間隔（%.1f秒）／ 縦の最大 ＝ %.2f", utility_settings.evaluate_interval, max_score);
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