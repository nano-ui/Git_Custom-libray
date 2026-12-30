#include "SoldierThoughtsComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIComponent.h"
#include "Gameplay\Components\AI\Situation\SituationBattleComponent.h"
#include "Gameplay\Components\Debug\OverheadTextComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Serialization\JsonSerializer.h"
#include "Utility\ConvertUtility.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>

namespace
{
	constexpr float DEFALUT_TURN_AWAY_RATOI = 0.2f;	//背を向けて逃げる閾値の初期値
	constexpr float DEFALUT_LIMIT_ATTACK = 0.5f;
	const std::string BEHIND_BONUS_NAME = u8"背面度";
	const std::string TARGET_HEALTH_BONUS_NAME = u8"対象の体力";
	const std::string ALLIES_BONUS_NAME = u8"周囲の味方の割合";
}

//コンストラクタ
SoldierThoughtsComponent::SoldierThoughtsComponent()
{
	SetComponentName(u8"兵士の思考");
	thougths_map = {};
	current_thougths = SoldierThougths::None;
	withdraw_thoughts = SoldierWithdrawThoughts::None;
	turn_away_ratoi = DEFALUT_TURN_AWAY_RATOI;
	limit_attack = DEFALUT_LIMIT_ATTACK;
	circumvention_weight = 0.3f;

	attack_text = u8"攻める！";
	attack_behind_text = u8"背後から叩く！";
	attack_together_text = u8"一緒にかかれ！";
	attack_finish_text = u8"押し切る！";
	circumvention_text = u8"背中を取る";
	wait_and_see_text = u8"下がって助けを呼ぶ";
	desperate_text = u8"逃げろ！";
}

//デストラクタ
SoldierThoughtsComponent::~SoldierThoughtsComponent() = default;

//初期化
void SoldierThoughtsComponent::Initialize()
{
	Component::Initialize();
	SetupThoughts();
}

//更新
void SoldierThoughtsComponent::Update(float elapsed_time)
{



}

//Gui表示
void SoldierThoughtsComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DrawLinesFull))
	{
		constexpr float DRAG_SPPED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		constexpr float MAX_LIMIT = 1.0f;
		ImGui::DragFloat(u8"背を向ける割合", &turn_away_ratoi, DRAG_SPPED, MIN_LIMIT, MAX_LIMIT);
		ImGui::DragFloat(u8"回り込みの重み", &circumvention_weight, DRAG_SPPED, MIN_LIMIT, MAX_LIMIT);
		ImGui::DragFloat(u8"攻撃の下限値", &limit_attack, DRAG_SPPED, MIN_LIMIT, MAX_LIMIT);

		ImGui::Text(u8"現在の逃げる思考:");
		ImGui::SameLine();
		switch (withdraw_thoughts)
		{
		case SoldierWithdrawThoughts::None:
			ImGui::Text("None");
			break;
		case SoldierWithdrawThoughts::WaitAndSee:
			ImGui::Text(u8"様子見");
			break;
		case SoldierWithdrawThoughts::Desperate:
			ImGui::Text(u8"必死");
			break;
		default:
			break;
		}
	}
}

//JSON保存
void SoldierThoughtsComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"背を向ける割合", &turn_away_ratoi, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"回り込みの重み", &circumvention_weight, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"攻撃の下限値", &limit_attack, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：攻める", &attack_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：背後から攻める", &attack_behind_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：一緒に攻める", &attack_together_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：押し切る", &attack_finish_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：回り込む", &circumvention_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：様子見で退く", &wait_and_see_text, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"表示：必死で退く", &desperate_text, SerializeTarget::Detail);
}

//思考の枠組みの設定
void SoldierThoughtsComponent::SetupThoughts()
{
	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
	if (!utility_ai || !blackboard)return;

	size_t id = utility_ai->RegisterAction(u8"攻める");
	utility_ai->AddRequirements(id, u8"体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			constexpr float LIMIT_ATTACK = 0.5f;
			return LIMIT_ATTACK + (1.0f - LIMIT_ATTACK) * situation->CalculateHelthRatio();
		}
	);
	utility_ai->AddRequirements(id, u8"対象の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsTarget();
		}
	);
	utility_ai->AddBonus(id, BEHIND_BONUS_NAME, [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->CalculateBehindRatio();
		}
	);
	utility_ai->AddBonus(id, TARGET_HEALTH_BONUS_NAME, [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			if (!situation->GetTargetSelector())return 0.0f;
			return 1.0f - situation->CalculateTargetHelthRatio();
		}
	);
	utility_ai->AddBonus(id, ALLIES_BONUS_NAME, [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->CalculatePercentageAlliesVicinity();
		}
	);

	thougths_map[id] = SoldierThougths::Attack;

	id = utility_ai->RegisterAction(u8"退く");
	utility_ai->AddRequirements(id, u8"体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return (1.0f - situation->CalculateHelthRatio());
		}
	);
	utility_ai->AddRequirements(id, u8"対象の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsTarget();
		}
	);
	utility_ai->AddRequirements(id, u8"味方の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsPresenceAllies();
		}
	);
	utility_ai->AddRequirements(id, u8"周囲に味方がいない", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return 1.0f - situation->CalculatePercentageAlliesVicinity();
		}
	);
	utility_ai->AddBonus(id, u8"対象の体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			if (!situation->GetTargetSelector())return 0.0f;
			return situation->CalculateTargetHelthRatio();
		}
	);
	thougths_map[id] = SoldierThougths::Withdraw;

	id = utility_ai->RegisterAction(u8"回り込み");
	utility_ai->AddRequirements(id, u8"対象の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsTarget();
		}
	);
	utility_ai->AddRequirements(id, u8"味方の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsPresenceAllies();
		}
	);
	utility_ai->AddRequirements(id, u8"正面", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return 1.0f - situation->CalculateBehindRatio();
		}
	);
	utility_ai->AddRequirements(id, u8"対象に狙われていない", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return 1.0f - situation->IsBeginTargeted();
		}
	);
	utility_ai->AddBonus(id, u8"体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return 1.0f - situation->CalculateHelthRatio();
		}
	);
	utility_ai->AddBonus(id, u8"対象の体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->CalculateTargetHelthRatio();
		}
	);
	utility_ai->SetWeight(id, circumvention_weight);
	thougths_map[id] = SoldierThougths::Circumvention;

	utility_ai->RegisterCallback([this](size_t id)
		{
			withdraw_thoughts = SoldierWithdrawThoughts::None;
			if (id == NO_ACTION_ID)
			{
				current_thougths = SoldierThougths::None;
				UpdateOverheadText();
				return;
			}
			std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
			if (!blackboard)return;
			auto found = thougths_map.find(id);
			if (found == thougths_map.end())
			{
				LOG_WARNING({ u8"検索" }, u8"登録されていないIDが呼び出されました(ID:%zu)", id);
				return;
			}
			current_thougths = found->second;
			if (current_thougths == SoldierThougths::Withdraw)
			{
				withdraw_thoughts = DecideWithdrawThoughts();
			}
			UpdateOverheadText();
		}
	);
}

//逃げる思考
SoldierWithdrawThoughts SoldierThoughtsComponent::DecideWithdrawThoughts()
{
	std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
	if (!situation)return SoldierWithdrawThoughts::None;
	float helth_score = situation->CalculateHelthRatio();
	SoldierWithdrawThoughts result_thoughts = SoldierWithdrawThoughts::None;
	if (helth_score < turn_away_ratoi)result_thoughts = SoldierWithdrawThoughts::Desperate;
	else result_thoughts = SoldierWithdrawThoughts::WaitAndSee;
	return result_thoughts;
}

//頭上の表示を今の思考に合わせて更新する
void SoldierThoughtsComponent::UpdateOverheadText()
{
#ifdef _DEBUG
	std::shared_ptr<OverheadTextComponent> overhead_text = overhead_text_component.lock();
	if (!overhead_text)return;
	overhead_text->SetText(DecideThoughtText());
#endif
}

//今の思考から、頭上に出す言葉を選ぶ
const std::string& SoldierThoughtsComponent::DecideThoughtText() const
{
	static const std::string NO_TEXT = "";	//未選択のときは何も出さない

	switch (current_thougths)
	{
	case SoldierThougths::Attack:
	{
		//攻めるは「何が決め手で攻めたか」で言葉を変える
		//（決め手 ＝ UtilityAI の GetDecisionReason：一番大きいボーナスの名前）
		std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
		if (!utility_ai)return attack_text;
		const std::string reason = utility_ai->GetDecisionReason();
		if (reason == BEHIND_BONUS_NAME)return attack_behind_text;
		if (reason == ALLIES_BONUS_NAME)return attack_together_text;
		if (reason == TARGET_HEALTH_BONUS_NAME)return attack_finish_text;
		return attack_text;
	}
	case SoldierThougths::Circumvention:
		//回り込みは、必須条件（正面・狙われていない）がそろったときだけ選ばれるので、言葉は1つ
		return circumvention_text;
	case SoldierThougths::Withdraw:
		//退くは、孤立しているときだけ選ばれる（必須条件「周囲に味方がいない」）ので、どちらも助けを求める言葉
		return (withdraw_thoughts == SoldierWithdrawThoughts::Desperate) ? desperate_text : wait_and_see_text;
	default:
		return NO_TEXT;
	}
}

//UtilityAIComponentの設定
void SoldierThoughtsComponent::SetUtilityAiComponent(std::shared_ptr<UtilityAIComponent> utility_ai)
{
	utility_ai_component = utility_ai;
}

//SituationBattleComponentの設定
void SoldierThoughtsComponent::SetSituationBattleComponent(std::shared_ptr<SituationBattleComponent> situation)
{
	battle_situation = situation;
}

//Blackboardの設定
void SoldierThoughtsComponent::SetBlackboard(std::shared_ptr<Blackboard> board)
{
	blackboard_component = board;
}

//現在の思考を取得
int SoldierThoughtsComponent::GetCurrentThougths() const
{
	return static_cast<int>(current_thougths);
}

//現在の逃げる思考を取得
int SoldierThoughtsComponent::GetWithdrawThoughts() const
{
	return static_cast<int>(withdraw_thoughts);
}

//頭上の表示の設定
void SoldierThoughtsComponent::SetOverheadTextComponent(std::shared_ptr<OverheadTextComponent> component)
{
	overhead_text_component = component;
}
