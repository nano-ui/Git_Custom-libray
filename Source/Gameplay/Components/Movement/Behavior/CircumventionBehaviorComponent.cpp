#include "CircumventionBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\Movement\Move\CircularMove.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"

#include <imgui.h>

//コンストラクタ
CircumventionBehaviorComponent::CircumventionBehaviorComponent()
{
	SetComponentName(u8"回り込みの振る舞い");
	Initialize();
	circular_move = std::make_unique<CircularMove>();
}

//デストラクタ
CircumventionBehaviorComponent::~CircumventionBehaviorComponent() = default;

//初期化処理
void CircumventionBehaviorComponent::Initialize()
{
	rotation_direction = 1;
	orbit_radius = 5.0f;
	correction_power = 1.0f;
}

//Gui処理
void CircumventionBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPPED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		ImGui::DragFloat(u8"回る距離", &orbit_radius, DRAG_SPPED, MIN_LIMIT);
		ImGui::DragFloat(u8"補正の強さ", &correction_power, DRAG_SPPED, MIN_LIMIT);
		ImGui::Text(u8"回る向き:%s", (rotation_direction == 1) ? u8"右回り" : u8"左回り");
	}
}

//JSON保存処理
void CircumventionBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"回る距離", &orbit_radius, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"補正の強さ", &correction_power, SerializeTarget::Detail);
}

//移動の振る舞いの開始
void CircumventionBehaviorComponent::OnBehaviorStart()
{

}

//移動の振る舞いの更新処理
void CircumventionBehaviorComponent::UpdateBehavior(float elapsed_time)
{
	DirectX::XMFLOAT3 position = { 0.0f,0.0f,0.0f };
	float distance_sq = 0.0f;
	std::shared_ptr<MovementComponent> movement = GetMovementComponent();
	if (!TryGetTargetLocation(position, distance_sq))
	{
		if (movement)
		{
			constexpr float STOP_VELOCITY = 0.0f;
			movement->Move(STOP_VELOCITY, STOP_VELOCITY);
			return;
		}
	}
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	std::shared_ptr<TargetSelectorComponent> target_selector = GetTargetSelectorComponent();
	if (!my_transform || !target_selector)return;
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return;
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	DirectX::XMFLOAT3 target_position = target_transform->GetPosition();
	float max_speed = movement->GetMaxSpeed();
	DirectX::XMFLOAT3 velocity = circular_move->UpdateCircular(
		my_position,
		target_position,
		max_speed,
		rotation_direction,
		orbit_radius,
		correction_power
	);
	UpdateMove(elapsed_time, velocity, velocity);
}
