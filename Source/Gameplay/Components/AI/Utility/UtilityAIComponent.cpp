#include "UtilityAIComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"
#include "Utility\RandomUtility.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <Engine\Core\MacroTracy.h>

namespace
{
	constexpr float MIN_THINKING = 0.0f;
	constexpr float MAX_THINKING = 1.0f;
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

	time_spent_thinking = 0.0f;
	spent_random_thinking = RandomUtility::RandomFloat(MIN_THINKING, MAX_THINKING);
	current_action_id = NO_ACTION_ID;
	hash_id_list = {};
	select_action_function = {};
	utility_settings = {};
	utility_action_map = {};
	evaluation_count = 0;
	is_ones = true;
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
	else
	{
		time_spent_thinking = (is_ones) ? utility_settings.evaluate_interval + spent_random_thinking : utility_settings.evaluate_interval;
		is_ones = false;
	}

	//状況の数値化
	float highest_score = SELECT_SCORE_THRESHOLD;
	size_t highest_action_id = NO_ACTION_ID;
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

	++evaluation_count;
	//条件判定
	bool is_changed = (current_action_id != highest_action_id);
	current_action_id = highest_action_id;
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
		ImGui::Text(u8"思考タイマー:%.2f", time_spent_thinking);
		ImGui::Spacing();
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
	current_action_id = NO_ACTION_ID;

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
	if (current_action_id == NO_ACTION_ID)return u8"未選択";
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

//行動の取得（読み取り専用。見つからなければ nullptr）
const UtilityAction* UtilityAIComponent::FindAction(size_t action_id) const
{
	auto found = utility_action_map.find(action_id);
	if (found == utility_action_map.end())return nullptr;
	return &found->second;
}
