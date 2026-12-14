#include "SoldierThoughtsComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIComponent.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Serialization\JsonSerializer.h"
#include "Utility\ConvertUtility.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>

//コンストラクタ
SoldierThoughtsComponent::SoldierThoughtsComponent()
{
	SetComponentName(u8"兵士の思考");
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
	//ガード処理
	std::shared_ptr<HealthComponent> health = health_component.lock();
	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
	if (!health || !utility_ai|| !blackboard)return;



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
	std::shared_ptr<HealthComponent> health = health_component.lock();
	std::shared_ptr<UtilityAIComponent> utility_ai = utility_ai_component.lock();
	std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
	if (!health || !utility_ai || !blackboard)return;

	size_t id = utility_ai->RegisterAction(u8"攻める");
	utility_ai->AddRequirements(id, u8"体力", [this]()
		{
			std::shared_ptr<HealthComponent> health = health_component.lock();
			return ConvertUtility::ConvertNormalized(health->GetHealth(), 0.0f, health->GetMaxHealth());
		}
	);

	id = utility_ai->RegisterAction(u8"退く");
	utility_ai->AddRequirements(id, u8"体力", [this]()
		{
			std::shared_ptr<HealthComponent> health = health_component.lock();
			return ConvertUtility::ConvertInverseNormalized(health->GetHealth(), 0.0f, health->GetMaxHealth());
		}
	);

	utility_ai->RegisterCallback([this](size_t id)
		{
			std::string thouger = u8"現在の思考";
			std::shared_ptr<Blackboard> blackboard = blackboard_component.lock();
			blackboard->SetValue(thouger, id);
		}
	);
}

//HealthComponentの設定
void SoldierThoughtsComponent::SetHealthComponent(std::shared_ptr<HealthComponent> health)
{
	health_component = health;
}

//UtilityAIComponentの設定
void SoldierThoughtsComponent::SetUtilityAiComponent(std::shared_ptr<UtilityAIComponent> utility_ai)
{
	utility_ai_component = utility_ai;
}

//Blackboardの設定
void SoldierThoughtsComponent::SetBlackboard(std::shared_ptr<Blackboard> board)
{
	blackboard_component = board;
}
