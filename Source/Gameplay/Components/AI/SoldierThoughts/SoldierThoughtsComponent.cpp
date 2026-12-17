#include "SoldierThoughtsComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIComponent.h"
#include "Gameplay\Components\AI\Situation\SituationBattleComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Serialization\JsonSerializer.h"
#include "Utility\ConvertUtility.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>

//コンストラクタ
SoldierThoughtsComponent::SoldierThoughtsComponent()
{
	SetComponentName(u8"兵士の思考");
	thougths_map = {};
	current_thougths = SoldierThougths::None;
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

	}
}

//JSON保存
void SoldierThoughtsComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);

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
			return situation->CalculateHelthRatio();
		}
	);
	utility_ai->AddRequirements(id, u8"対象の存在", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->IsTarget();
		}
	);
	utility_ai->AddBonus(id, u8"正面", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			return situation->CalculateBehindRatio();
		}
	);
	utility_ai->AddBonus(id, u8"対象の体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			if (!situation->GetTargetSelector())return 0.0f;
			return 1.0f - situation->CalculateTargetHelthRatio();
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
	utility_ai->AddBonus(id, u8"対象の体力", [this]()
		{
			std::shared_ptr<SituationBattleComponent> situation = battle_situation.lock();
			if (!situation)return 0.0f;
			if (!situation->GetTargetSelector())return 0.0f;
			return situation->CalculateTargetHelthRatio();
		}
	);
	thougths_map[id] = SoldierThougths::Withdraw;

	utility_ai->RegisterCallback([this](size_t id)
		{
			std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
			if (!blackboard)return;
			auto found = thougths_map.find(id);
			if (found == thougths_map.end())
			{
				if (found->second == SoldierThougths::None)
				{
					current_thougths = found->second;
					return;
				}
				LOG_WARNING({ u8"検索" }, u8"登録されていないIDが呼び出されました(ID:%zu)", id);
				return;
			}
			current_thougths = found->second;
		}
	);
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
