#include "HearsayComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\Sensor\SquadSensorComponent.h"

#include <imgui.h>

namespace
{
	constexpr float DEFAULT_LIMIT_RATIO = 0.5f;
}

//コンストラクタ
HearsayComponent::HearsayComponent()
{
	SetComponentName(u8"情報伝聞");
	limit_ratio = DEFAULT_LIMIT_RATIO;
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

	float hate_point = 0.0f;
	if (hate->HasTarget())
	{
		hate_point = hate->GetFindHate(hate->GetTopHateTargetId());
	}
	else
	{
		hate_point = hate->GetLimitHate();
	}
	float limit = hate_point * limit_ratio;
	//今の相手のヘイトを基準に、聞いた敵の上限を決める
	for (const auto& [target_id, number] : squad_sensor->GetTargetList())
	{
		hate->AddCappedHate(target_id, elapsed_time, limit);
	}
}

//Gui表示
void HearsayComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float MIN_RATIO = 0.0f;
		constexpr float MAX_RATIO = 1.0f;
		ImGui::DragFloat(u8"制限の割合", &limit_ratio, DRAG_SPEED, MIN_RATIO, MAX_RATIO);
	}
}

//JSON保存
void HearsayComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"制限の割合", &limit_ratio, SerializeTarget::Detail);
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
