#include "WithdrawBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Common\Blackboard.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Movement\Move\LinearMove.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"

#include "imgui.h"

//コンストラクタ
WithdrawBehaviorComponent::WithdrawBehaviorComponent()
{
	SetComponentName(u8"退避の振る舞い");
	Initialize();
	linear_move = std::make_unique<LinearMove>();
}

//デストラクタ
WithdrawBehaviorComponent::~WithdrawBehaviorComponent() = default;

//初期化処理
void WithdrawBehaviorComponent::Initialize()
{
	limit_distance = 20.0f;
	face_target_hash = UINT32_MAX;
	face_target_value = MISMATCHED_VALUES;
	is_face_target = false;
}

//Gui処理
void WithdrawBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DrawLinesFull))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		ImGui::DragFloat(u8"制限距離", &limit_distance, DRAG_SPEED, MIN_LIMIT);
	}
}

//JSON保存処理
void WithdrawBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"制限距離", &limit_distance, SerializeTarget::Detail);
}

//移動の振る舞いの更新処理
void WithdrawBehaviorComponent::UpdateBehavior(float elapsed_time)
{
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	if (!my_transform)return;
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	DirectX::XMFLOAT3 move_velocity = { 0.0f,0.0f,0.0f };
	DirectX::XMFLOAT3 target_position = { 0.0f,0.0f,0.0f };
	float distance_sq = 0.0f;
	std::shared_ptr<MovementComponent> movement = GetMovementComponent();
	if (!movement)return;
	constexpr float STOP_VELOCITY = 0.0f;
	if (!TryGetTargetLocation(target_position, distance_sq))
	{
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
		return;
	}
	float limit_distance_sq = limit_distance * limit_distance;
	if (distance_sq >= limit_distance_sq)
	{
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
		return;
	}
	//移動速度を算出
	move_velocity = linear_move->UpdateLiner(my_position, target_position, movement->GetMaxSpeed());
	constexpr float REVERSE = -1.0f;
	move_velocity.x *= REVERSE;
	move_velocity.y *= REVERSE;
	move_velocity.z *= REVERSE;
	DirectX::XMFLOAT3 turn_velocity = move_velocity;
	//移動処理
	if (is_face_target && IsSpecifiedValueEqual(face_target_hash, face_target_value))
	{
		turn_velocity.x *= REVERSE;
		turn_velocity.y *= REVERSE;
		turn_velocity.z *= REVERSE;
	}
	UpdateMove(elapsed_time, move_velocity, turn_velocity);
}

//向く方向の設定
void WithdrawBehaviorComponent::SetFaceTargetCondition(const std::string& key_name, const int condition_value)
{
	face_target_hash = Blackboard::GetKeyId(key_name);
	face_target_value = condition_value;
	is_face_target = true;
}
