#include "SoldierThoughtsComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>

//コンストラクタ
SoldierThoughtsComponent::SoldierThoughtsComponent()
{
	SetComponentName(u8"兵士の思考");
	blackboard = std::make_shared<Blackboard>();
	utility_ai = std::make_shared<UtilityAIComponent>();
}

//デストラクタ
SoldierThoughtsComponent::~SoldierThoughtsComponent() = default;

//初期化
void SoldierThoughtsComponent::Initialize()
{

}

//更新
void SoldierThoughtsComponent::Update(float elapsed_time)
{
	if (!health.lock())return;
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

}

//思考の枠組みの設定
void SoldierThoughtsComponent::SetupThoughts()
{

}

//HealthComponentの設定
void SoldierThoughtsComponent::SetHealthComponent(std::shared_ptr<HealthComponent> health_component)
{
	health = health_component;
}
