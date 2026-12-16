#include "UtilityAIDebugComponent.h"
#include "UtilityAIComponent.h"
#include "Editor\Debug\DebugDrawUtility.h"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

namespace
{
	constexpr ImU32 BASE_COLOR = IM_COL32(110, 130, 160, 255);		//積み上げ帯の基礎部分（必須条件×重み）
	constexpr ImU32 INERTIA_COLOR = IM_COL32(230, 200, 60, 255);	//積み上げ帯の維持ボーナス
	constexpr ImU32 WINNER_COLOR = IM_COL32(255, 210, 80, 255);		//選ばれている行動の見出し（金）
	constexpr ImU32 DIM_COLOR = IM_COL32(150, 150, 150, 255);		//選ばれていない行動の見出し
	constexpr float MARKER_ALPHA = 0.35f;							//履歴グラフの切り替わりの縦帯の濃さ
	constexpr size_t NO_ACTION_ID = 0;								//「除く行動なし」を表すID（ユーティリティAIで未選択は0）
	constexpr float NORMALIZED_MIN = 0.0f;							//条件の値の下限
	constexpr float NORMALIZED_MAX = 1.0f;							//条件の値の上限
	constexpr float BONUS_BASE = 1.0f;								//スコア式「(1 ＋ ボーナス)」の1

	constexpr const char* BREAKDOWN_HELP = u8"帯の長さ ＝ スコア\n灰青：基礎（必須条件×重み）\n色付き：ボーナス条件\n黄：維持ボーナス\n金の枠：選ばれている行動\n\n帯にマウスを乗せると詳しい値を表示";
	constexpr const char* THRESHOLD_HELP = u8"赤：値がここに入ると行動が切り替わる\n緑：今の行動が続く\n灰：選ばれないまま\n\n白の三角：今の値\n赤の線：切り替わる値\n黄の矢印：境目までの距離\n黄の枠：一番切り替わりに近い条件\n\n注意：条件を1つだけ動かした場合の目安です";
	constexpr const char* HISTORY_HELP = u8"線：行動ごとのスコア\n縦の帯：行動が切り替わった時点（色 ＝ 切り替わった先の行動）\n右端の点：最新の値\n\nグラフにマウスを乗せると、その時点の値を表示";
	constexpr const char* NEAREST_MARK = u8"  [!]";	//一番近い境目を含む行動の見出しに付ける印
}

//コンストラクタ
UtilityAIDebugComponent::UtilityAIDebugComponent()
{
	SetComponentName(u8"ユーティリティAIデバッグ");
	Initialize();
}

//デストラクタ
UtilityAIDebugComponent::~UtilityAIDebugComponent() = default;

//初期化処理
void UtilityAIDebugComponent::Initialize()
{
	Component::Initialize();
	last_evaluation_count = 0;
	score_history.clear();
	selected_history.Clear();
}

//更新処理
void UtilityAIDebugComponent::Update(float elapsed_time)
{
	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	if (!utility_ai)return;

	//評価回数が増えたときだけ記録する（数字を1つ比べるだけなので軽い）
	const size_t evaluation_count = utility_ai->GetEvaluationCount();
	if (evaluation_count == last_evaluation_count)return;
	last_evaluation_count = evaluation_count;
	RecordHistory(*utility_ai);
}

//Gui処理
void UtilityAIDebugComponent::RenderGui()
{
	if (!ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))return;

	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	if (!utility_ai)
	{
		ImGui::TextDisabled(u8"ユーティリティAIが設定されていません");
		return;
	}

	ImGui::Indent();
	if (ImGui::TreeNode(u8"判断の内訳"))
	{
		RenderBreakdown(*utility_ai);
		ImGui::TreePop();
	}
	if (ImGui::TreeNode(u8"切り替わりの境目"))
	{
		RenderThreshold(*utility_ai);
		ImGui::TreePop();
	}
	if (ImGui::TreeNode(u8"スコアの履歴"))
	{
		RenderHistory(*utility_ai);
		ImGui::TreePop();
	}
	ImGui::Unindent();
}

//対象のユーティリティAIを設定
void UtilityAIDebugComponent::SetUtilityAiComponent(std::shared_ptr<UtilityAIComponent> utility_ai)
{
	utility_ai_component = utility_ai;
}

//判断の決め手となった条件名の取得
std::string UtilityAIDebugComponent::GetDecisionReason() const
{
	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	if (!utility_ai)return u8"なし";
	const UtilityAction* action = utility_ai->FindAction(utility_ai->GetCurrentActionId());
	if (!action)return u8"未選択";

	//同じ行動のボーナス条件にはどれも「必須の積×重み」が掛かるので、値が一番大きい条件が加点への貢献も一番大きい
	const UtilityCondition* top_bonus = nullptr;
	for (const UtilityCondition& condition : action->bonus_conditions)
	{
		if (!top_bonus || condition.latest_score > top_bonus->latest_score)top_bonus = &condition;
	}
	if (top_bonus && top_bonus->latest_score > NORMALIZED_MIN)return top_bonus->condition_name;

	//加点が1つも無い場合は、必須条件の中で値が一番高いものを決め手とする
	const UtilityCondition* top_required = nullptr;
	for (const UtilityCondition& condition : action->required_conditions)
	{
		if (!top_required || condition.latest_score > top_required->latest_score)top_required = &condition;
	}
	return top_required ? top_required->condition_name : u8"なし";
}

//履歴の記録
void UtilityAIDebugComponent::RecordHistory(const UtilityAIComponent& utility_ai)
{
	for (size_t action_id : utility_ai.GetActionOrder())
	{
		//RingBuffer は大きさを渡さないと作れないので try_emplace を使う（既にあれば何もしない）
		RingBuffer<float>& history = score_history.try_emplace(action_id, HISTORY_CAPACITY).first->second;
		const UtilityAction* action = utility_ai.FindAction(action_id);
		history.Add(action ? action->latest_score : NORMALIZED_MIN);
	}
	selected_history.Add(utility_ai.GetCurrentActionId());
}

//全行動の最高スコアを取得
float UtilityAIDebugComponent::GetBestScore(const UtilityAIComponent& utility_ai, size_t except_id)
{
	float best_score = NORMALIZED_MIN;
	for (size_t action_id : utility_ai.GetActionOrder())
	{
		if (action_id == except_id)continue;
		const UtilityAction* action = utility_ai.FindAction(action_id);
		if (action)best_score = (std::max)(best_score, action->latest_score);
	}
	return best_score;
}

//判断の内訳の描画
void UtilityAIDebugComponent::RenderBreakdown(const UtilityAIComponent& utility_ai)
{
	DebugDrawUtility::HelpMarker(BREAKDOWN_HELP);

	const std::vector<size_t>& action_order = utility_ai.GetActionOrder();
	const float max_score = GetBestScore(utility_ai, NO_ACTION_ID);
	std::vector<DebugDrawUtility::BarSegment> segments;	//行ごとに使い回す

	for (size_t i = 0; i < action_order.size(); ++i)
	{
		const UtilityAction* action = utility_ai.FindAction(action_order[i]);
		if (!action)continue;
		const bool is_current = (action->action_id == utility_ai.GetCurrentActionId());
		const float base_unit = action->latest_required_score * action->weight;	//ボーナス1点あたりのスコア

		//区間：基礎 → 各ボーナス（番号から色を自動生成）→ 維持ボーナス
		segments.clear();
		segments.push_back({ base_unit, BASE_COLOR });
		for (size_t b = 0; b < action->bonus_conditions.size(); ++b)
		{
			segments.push_back({ base_unit * action->bonus_conditions[b].latest_score, DebugDrawUtility::GetIndexColor(static_cast<int>(b)) });
		}
		segments.push_back({ base_unit * action->latest_inertia_score, INERTIA_COLOR });

		ImGui::PushID(static_cast<int>(i));
		if (DebugDrawUtility::StackedBar("##bar", action->action_name.c_str(), segments, action->latest_score, max_score, is_current))
		{
			//マウスを乗せたときだけ詳しい値を出す
			ImGui::BeginTooltip();
			ImGui::Text(u8"必須 %.2f × (1 + 加点 %.2f + 維持 %.2f) × 重み %.2f",
				action->latest_required_score, action->latest_bonus_score, action->latest_inertia_score, action->weight);
			ImGui::Separator();
			for (const UtilityCondition& condition : action->required_conditions)
			{
				ImGui::Text(u8"必須 %s : %.2f", condition.condition_name.c_str(), condition.latest_score);
			}
			for (size_t b = 0; b < action->bonus_conditions.size(); ++b)
			{
				const UtilityCondition& condition = action->bonus_conditions[b];
				ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(DebugDrawUtility::GetIndexColor(static_cast<int>(b))),
					u8"加点 %s : %.2f (+%.2f)", condition.condition_name.c_str(), condition.latest_score, base_unit * condition.latest_score);
			}
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(INERTIA_COLOR), u8"維持 : %.2f (+%.2f)", action->latest_inertia_score, base_unit * action->latest_inertia_score);
			ImGui::EndTooltip();
		}
		ImGui::PopID();
	}

	//一番伝えたい「決め手」だけを、金色で1行に出す
	const UtilityAction* current = utility_ai.FindAction(utility_ai.GetCurrentActionId());
	if (!current)return;
	ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(WINNER_COLOR), u8"決め手：%s", GetDecisionReason().c_str());
	ImGui::SameLine();
	ImGui::TextDisabled(u8"差 %.2f", current->latest_score - GetBestScore(utility_ai, current->action_id));
}

//切り替わりの境目の描画
void UtilityAIDebugComponent::RenderThreshold(const UtilityAIComponent& utility_ai)
{
	DebugDrawUtility::HelpMarker(THRESHOLD_HELP);

	//1行ぶんの計算結果（先に全部計算してから描く。一番近い境目を強調するため）
	struct ThresholdRow
	{
		size_t action_index;					//どの行動の条件か（見出しを出すために使う）
		bool is_current;						//その行動が今選ばれているか
		bool has_threshold;						//境目を計算できたか
		DebugDrawUtility::GaugeRow gauge;		//描画に渡す情報
	};

	//----- 1. 全部の行を計算する（デバッグ表示が開いているときだけ動く） -----
	std::vector<ThresholdRow> rows;
	const std::vector<size_t>& action_order = utility_ai.GetActionOrder();
	const float top_score = GetBestScore(utility_ai, NO_ACTION_ID);

	for (size_t i = 0; i < action_order.size(); ++i)
	{
		const UtilityAction* action = utility_ai.FindAction(action_order[i]);
		if (!action)continue;
		const bool is_current = (action->action_id == utility_ai.GetCurrentActionId());

		//比べる相手：選ばれている行動なら「2位」、選ばれていない行動なら「1位」
		const float rival_score = is_current ? GetBestScore(utility_ai, action->action_id) : top_score;

		//1行を作る（選ばれている行動は「下がると負ける」、選ばれていない行動は「上がると勝つ」）
		auto make_row = [&](const UtilityCondition& condition, float threshold, bool has_threshold)
			{
				const bool is_reachable = has_threshold && (threshold > NORMALIZED_MIN) && (is_current || threshold <= NORMALIZED_MAX);
				DebugDrawUtility::GaugeZone zone = DebugDrawUtility::GaugeZone::None;
				if (has_threshold)zone = is_current ? DebugDrawUtility::GaugeZone::SwitchBelow : DebugDrawUtility::GaugeZone::SwitchAbove;
				rows.push_back({ i, is_current, has_threshold, { condition.condition_name.c_str(), condition.latest_score, threshold, zone, is_reachable, false } });
			};

		//必須条件：スコアはこの条件について直線なので、相手と同点になる値を割り算で求められる
		for (size_t r = 0; r < action->required_conditions.size(); ++r)
		{
			float other_product = NORMALIZED_MAX;
			for (size_t o = 0; o < action->required_conditions.size(); ++o)
			{
				if (o != r)other_product *= action->required_conditions[o].latest_score;
			}
			const float slope = action->weight * other_product * (BONUS_BASE + action->latest_bonus_score + action->latest_inertia_score);
			const bool has_threshold = (slope > NORMALIZED_MIN);
			make_row(action->required_conditions[r], has_threshold ? rival_score / slope : NORMALIZED_MIN, has_threshold);
		}

		//ボーナス条件：相手と同点になる値は「相手÷(重み×必須の積) − 1 − 他の加点 − 維持」
		const float base_unit = action->weight * action->latest_required_score;
		for (const UtilityCondition& condition : action->bonus_conditions)
		{
			const float other_bonus = action->latest_bonus_score - condition.latest_score;
			const bool has_threshold = (base_unit > NORMALIZED_MIN);
			const float threshold = has_threshold ? (rival_score / base_unit) - BONUS_BASE - other_bonus - action->latest_inertia_score : NORMALIZED_MIN;
			make_row(condition, threshold, has_threshold);
		}
	}

	//----- 2. 一番切り替わりに近い行に印を付ける -----
	ThresholdRow* nearest_row = nullptr;
	float nearest_distance = FLT_MAX;
	for (ThresholdRow& row : rows)
	{
		if (!row.gauge.is_reachable)continue;
		const float distance = std::fabs(std::clamp(row.gauge.threshold, NORMALIZED_MIN, NORMALIZED_MAX) - row.gauge.value);
		if (distance < nearest_distance)
		{
			nearest_distance = distance;
			nearest_row = &row;
		}
	}
	if (nearest_row)nearest_row->gauge.is_highlighted = true;

	//----- 3. 描く（行動ごとに TreeNode で小分けにする） -----
		//rows は行動の登録順に並んでいるので、同じ行動の行は必ず連続している
	size_t row_index = 0;
	while (row_index < rows.size())
	{
		const size_t action_index = rows[row_index].action_index;
		const bool is_current = rows[row_index].is_current;

		//この行動の行の範囲 [row_index, group_end) を求め、一番近い境目を含むかも調べる
		size_t group_end = row_index;
		bool has_nearest = false;
		while (group_end < rows.size() && rows[group_end].action_index == action_index)
		{
			if (rows[group_end].gauge.is_highlighted)has_nearest = true;
			++group_end;
		}

		const UtilityAction* action = utility_ai.FindAction(action_order[action_index]);
		const char* action_name = action ? action->action_name.c_str() : "";

		//見出し：選ばれている行動は金色で、最初から開いておく
		ImGui::PushID(static_cast<int>(action_index));
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(is_current ? WINNER_COLOR : DIM_COLOR));
		const ImGuiTreeNodeFlags flags = is_current ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None;
		const bool is_open = ImGui::TreeNodeEx("##action", flags, "%s%s", action_name, has_nearest ? NEAREST_MARK : "");
		ImGui::PopStyleColor();

		if (is_open)
		{
			for (size_t i = row_index; i < group_end; ++i)
			{
				const ThresholdRow& row = rows[i];
				ImGui::PushID(static_cast<int>(i));
				if (DebugDrawUtility::ThresholdGauge("##gauge", row.gauge))
				{
					//マウスを乗せたときだけ文章で説明する
					ImGui::BeginTooltip();
					ImGui::Text(u8"今の値 %.2f", row.gauge.value);
					if (!row.has_threshold)ImGui::Text(u8"この条件だけでは切り替わらない（他の必須条件が0）");
					else if (!row.gauge.is_reachable)ImGui::Text(u8"0〜1 の範囲では切り替わらない（境目 %.2f）", row.gauge.threshold);
					else if (row.is_current)ImGui::Text(u8"%.2f を下回ると切り替わる", row.gauge.threshold);
					else ImGui::Text(u8"%.2f を上回ると切り替わる", row.gauge.threshold);
					ImGui::EndTooltip();
				}
				ImGui::PopID();
			}
			ImGui::TreePop();
		}
		ImGui::PopID();

		row_index = group_end;	//次の行動へ
	}
}

//スコアの履歴の描画
void UtilityAIDebugComponent::RenderHistory(const UtilityAIComponent& utility_ai)
{
	DebugDrawUtility::HelpMarker(HISTORY_HELP);

	const std::vector<size_t>& action_order = utility_ai.GetActionOrder();

	//行動ごとの折れ線（色は登録順の番号から自動生成）
	std::vector<DebugDrawUtility::LineSeries> series;
	for (size_t i = 0; i < action_order.size(); ++i)
	{
		const UtilityAction* action = utility_ai.FindAction(action_order[i]);
		auto history = score_history.find(action_order[i]);
		if (!action || history == score_history.end())continue;
		series.push_back({ action->action_name.c_str(), DebugDrawUtility::GetIndexColor(static_cast<int>(i)), &history->second });
	}

	//行動が切り替わった時点に、切り替わった先の行動の色で縦帯を付ける
	std::vector<DebugDrawUtility::LineMarker> markers;
	const size_t selected_count = selected_history.Size();
	for (size_t s = 1; s < selected_count; ++s)
	{
		const size_t now_id = selected_history.At(s);
		if (selected_history.At(s - 1) == now_id)continue;
		auto found = std::find(action_order.begin(), action_order.end(), now_id);
		if (found == action_order.end())continue;
		const int color_index = static_cast<int>(std::distance(action_order.begin(), found));
		markers.push_back({ selected_count - 1 - s, DebugDrawUtility::FadeColor(DebugDrawUtility::GetIndexColor(color_index), MARKER_ALPHA) });
	}

	DebugDrawUtility::LineGraph("##history", series, markers, HISTORY_CAPACITY);
}