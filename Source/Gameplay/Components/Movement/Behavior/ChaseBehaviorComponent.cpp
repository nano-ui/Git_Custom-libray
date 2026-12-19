#include "ChaseBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\Movement\Move\LinearMove.h"

#include "imgui.h"

//コンストラクタ
ChaseBehaviorComponent::ChaseBehaviorComponent()
{
	SetComponentName(u8"追跡の振る舞い");
	Initialize();
	linear_move = std::make_unique<LinearMove>();
}

//デストラクタ
ChaseBehaviorComponent::~ChaseBehaviorComponent() = default;

//初期化処理
void ChaseBehaviorComponent::Initialize()
{
	stop_distance = 1.5f;
}

//Gui処理
void ChaseBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		ImGui::DragFloat(u8"停止距離", &stop_distance, DRAG_SPEED, MIN_LIMIT);
	}
}

//JSON保存処理
void ChaseBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"停止距離", &stop_distance, SerializeTarget::Detail);
}

//移動の振る舞いの更新処理
void ChaseBehaviorComponent::UpdateBehavior(float elapsed_time)
{
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	if (!my_transform)return;
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	DirectX::XMFLOAT3 move_velocity = { 0.0f,0.0f,0.0f };
	DirectX::XMFLOAT3 target_position = { 0.0f,0.0f,0.0f };
	constexpr DirectX::XMFLOAT3 STOP_DIRECTION = { 0.0f,0.0f,0.0f };
	float distance_sq = 0.0f;
	if (!TryGetTargetLocation(target_position, distance_sq))
	{
		UpdateMove(elapsed_time, STOP_DIRECTION, STOP_DIRECTION);
		return;
	}
	//移動速度を算出
	std::shared_ptr<MovementComponent> movement = GetMovementComponent();
	if (!movement)return;
	move_velocity = linear_move->UpdateLiner(my_position, target_position, movement->GetMaxSpeed());
	float limit_distance_sq = stop_distance * stop_distance;
	if (distance_sq <= limit_distance_sq)
	{
		UpdateMove(elapsed_time, STOP_DIRECTION, move_velocity);
		return;
	}

	//移動処理
	UpdateMove(elapsed_time, move_velocity, move_velocity);
}