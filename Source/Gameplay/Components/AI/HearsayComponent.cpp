#include "HearsayComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\Sensor\SquadSensorComponent.h"

#include <imgui.h>
#include <cstdint>

//コンストラクタ
HearsayComponent::HearsayComponent()
{

}

//デストラクタ
HearsayComponent::~HearsayComponent() = default;

//初期化
void HearsayComponent::Initialize()
{

}

//更新
void HearsayComponent::Update(float elapsed_time)
{
	//ガード処理
	std::shared_ptr<SquadSensorComponent> squad_sensor = squad_sensor_component.lock();
	std::shared_ptr<HateComponent> hate = hate_component.lock();
	if (!squad_sensor || !hate)return;

	for (const auto& [target_id, number] : squad_sensor->GetTargetList())
	{

	}

}

//Gui表示
void HearsayComponent::RenderGui()
{

}

//JSON保存
void HearsayComponent::SetupSerialization(JsonSerializer* serializer)
{

}

//HateComponentの設定
void HearsayComponent::SetHateComponent(std::shared_ptr<HateComponent> component)
{
	hate_component = component;
}

//SquadSensorComponentの設定
void HearsayComponent::SetSquadSensorComponent(std::shared_ptr<SquadSensorComponent> component)
{
	squad_sensor_component = component;
}
