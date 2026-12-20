#include "MovementBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Common\Blackboard.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"

#include <imgui.h>

namespace
{
	constexpr int MISMATCHED_VALUES = -1;	//どの条件とも一致しない
}

//コンストラクタ
MovementBehaviorComponent::MovementBehaviorComponent()
{
	SetComponentName(u8"動きの振る舞い");
	Initialize();
}

//デストラクタ
MovementBehaviorComponent::~MovementBehaviorComponent() = default;

//初期化処理
void MovementBehaviorComponent::Initialize()
{
	hash_key = UINT32_MAX;
	value = MISMATCHED_VALUES;
	is_setting = false;
	previous_movement = false;
}

//更新処理
void MovementBehaviorComponent::Update(float elapsed_time)
{
	//ガード処理
	if (!is_active)return;

	//条件が設定されていなければ常に動く。設定されていれば条件が合うときだけ動く
	bool is_running = !is_setting || IsSpecifiedValueEqual();

	if (is_running)
	{
		UpdateBehavior(elapsed_time);
	}
	else if (previous_movement)
	{
		//動いていた → 止まった瞬間だけ入力を消す
		StopMove();
	}
	previous_movement = is_running;
}

//Gui処理
void MovementBehaviorComponent::RenderGui()
{

}

//JSON保存処理
void MovementBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{

}

//対象の場所を取得できるか試す
bool MovementBehaviorComponent::TryGetTargetLocation(DirectX::XMFLOAT3& position, float& distance_sq)
{
	//ガード処理
	std::shared_ptr<TargetSelectorComponent> target_selector = target_selector_component.lock();
	if (!target_selector)return false;
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return false;
	std::shared_ptr<TransformComponent> my_transform = transform_component.lock();
	if (!my_transform)return false;
	//座標の取得
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	position = target_transform->GetPosition();
	position.y = my_position.y;
	//距離の算出
	DirectX::XMVECTOR my_vec = DirectX::XMLoadFloat3(&my_position);
	DirectX::XMVECTOR target_vec = DirectX::XMLoadFloat3(&position);
	DirectX::XMVECTOR distance_vec = DirectX::XMVectorSubtract(target_vec, my_vec);
	//長さの算出
	distance_vec = DirectX::XMVector3LengthSq(distance_vec);
	DirectX::XMStoreFloat(&distance_sq, distance_vec);
	return true;
}

//実際の移動処理
void MovementBehaviorComponent::UpdateMove(
	float elapsed_time, 
	DirectX::XMFLOAT3 move_velocity,
	DirectX::XMFLOAT3 turn_direction)
{
	std::shared_ptr<MovementComponent> movement = movement_component.lock();
	if (!movement)return;
	//長さの算出
	float move_length = std::sqrtf((move_velocity.x * move_velocity.x) + (move_velocity.z * move_velocity.z));
	//長さのガード処理
	constexpr float EPSILON_DISTANCE = 1.0E-4F;
	if (move_length <= EPSILON_DISTANCE)
	{
		constexpr float STOP_VELOCITY = 0.0f;
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
	}
	else
	{
		//方向の正規化
		float move_direction_x = move_velocity.x / move_length;
		float move_direction_z = move_velocity.z / move_length;
		//移動・回転
		movement->Move(move_direction_x, move_direction_z);
	}
	movement->Turn(elapsed_time, turn_direction.x, turn_direction.z);
}

//停止処理
void MovementBehaviorComponent::StopMove()
{
	std::shared_ptr<MovementComponent> movement = movement_component.lock();
	if (movement)
	{
		constexpr float STOP_VELOCITY = 0.0f;
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
	}
}

//指定の値を等しいか判定
bool MovementBehaviorComponent::IsSpecifiedValueEqual()
{
	std::shared_ptr<Blackboard> board = blackboard.lock();
	if (!board)return false;
	int target_value = MISMATCHED_VALUES;
	target_value = board->GetValue(hash_key, target_value);
	return (value == target_value);
}

//TransformComponentの設定
void MovementBehaviorComponent::SetTransformComponent(std::shared_ptr<TransformComponent> transform)
{
	transform_component = transform;
}

//TargetSelectorComponentの設定
void MovementBehaviorComponent::SetTargetSelectorComponent(std::shared_ptr<TargetSelectorComponent> target_selector)
{
	target_selector_component = target_selector;
}

//MovementComponentの設定
void MovementBehaviorComponent::SetMovementComponent(std::shared_ptr<MovementComponent> movement)
{
	movement_component = movement;
}

//Blackboardの設定
void MovementBehaviorComponent::SetBlackboard(std::shared_ptr<Blackboard> board)
{
	blackboard = board;
}

//文字列をハッシュに変換して設定
void MovementBehaviorComponent::SetActivationCondition(const std::string& key_name, const int condition_value)
{
	std::shared_ptr<Blackboard> board = blackboard.lock();
	if (!board)return;
	hash_key = board->GetKeyId(key_name);
	value = condition_value;
	is_setting = true;
}

//TransformComponentの取得
std::shared_ptr<TransformComponent> MovementBehaviorComponent::GetTransformComponent()const
{
	return transform_component.lock();
}

//TargetSelectorComponentの取得
std::shared_ptr<TargetSelectorComponent> MovementBehaviorComponent::GetTargetSelectorComponent() const
{
	return target_selector_component.lock();
}

//MovementComponentの取得
std::shared_ptr<MovementComponent> MovementBehaviorComponent::GetMovementComponent() const
{
	return movement_component.lock();
}
