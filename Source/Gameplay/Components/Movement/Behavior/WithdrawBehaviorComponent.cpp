#include "WithdrawBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Common\Blackboard.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Movement\Move\LinearMove.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\AI\SoldierThoughts\SoldierThoughtsTypes.h"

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
	has_metting_point_hash = Blackboard::GetKeyId(has_metting_point_key);
	metting_point_position_hash = Blackboard::GetKeyId(metting_point_position_key);
	has_metting_point = false;
	metting_point_ratio = 1.0f;
}

//Gui処理
void WithdrawBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DrawLinesFull))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		constexpr float MAX_LIMIT_RATIO = 1.0f;
		ImGui::DragFloat(u8"制限距離", &limit_distance, DRAG_SPEED, MIN_LIMIT);
		ImGui::DragFloat(u8"合流の割合", &metting_point_ratio, DRAG_SPEED, MIN_LIMIT, MAX_LIMIT_RATIO);
	}
}

//JSON保存処理
void WithdrawBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"制限距離", &limit_distance, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"合流の割合", &metting_point_ratio, SerializeTarget::Detail);
}

//移動の振る舞いの更新処理
void WithdrawBehaviorComponent::UpdateBehavior(float elapsed_time)
{
	//ガード処理
	std::shared_ptr<Blackboard> blackboard = GetBlackboard();
	if (!blackboard)return;
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	if (!my_transform)return;
	std::shared_ptr<MovementComponent> movement = GetMovementComponent();
	if (!movement)return;
	//変数の設定
	has_metting_point = blackboard->GetValue(has_metting_point_hash, has_metting_point);
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	DirectX::XMFLOAT3 move_velocity = { 0.0f,0.0f,0.0f };
	DirectX::XMFLOAT3 target_position = { 0.0f,0.0f,0.0f };
	float distance_sq = 0.0f;
	constexpr float STOP_VELOCITY = 0.0f;
	//対象の位置を調べる
	if (!TryGetTargetLocation(target_position, distance_sq))
	{
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
		return;
	}
	//制限距離以上か調べる
	float limit_distance_sq = limit_distance * limit_distance;
	if (distance_sq >= limit_distance_sq)
	{
		movement->Move(STOP_VELOCITY, STOP_VELOCITY);
		return;
	}
	//移動速度を算出
	move_velocity = linear_move->UpdateLiner(my_position, target_position, movement->GetMaxSpeed());
	DirectX::XMVECTOR move_vec = DirectX::XMLoadFloat3(&move_velocity);
	move_vec = DirectX::XMVector3Normalize(move_vec);
	DirectX::XMStoreFloat3(&move_velocity, move_vec);
	//対象と反対の方向を算出
	constexpr float REVERSE = -1.0f;
	move_velocity.x *= REVERSE;
	move_velocity.y *= REVERSE;
	move_velocity.z *= REVERSE;
	//値の代入
	DirectX::XMFLOAT3 turn_velocity = move_velocity;
	DirectX::XMFLOAT3 travel_direction = move_velocity;
	has_metting_point = blackboard->GetValue(has_metting_point_key, has_metting_point);
	DirectX::XMFLOAT3 metting_point_position = { 0.0f,0.0f,0.0f };
	//メンバーがいるか確認
	if (has_metting_point && blackboard->TryGetValue(metting_point_position_hash, metting_point_position))
	{

		DirectX::XMVECTOR my_vec = DirectX::XMLoadFloat3(&my_position);
		DirectX::XMVECTOR metting_vec = DirectX::XMLoadFloat3(&metting_point_position);
		DirectX::XMVECTOR vector = DirectX::XMVectorSubtract(metting_vec, my_vec);
		vector = DirectX::XMVector3Normalize(vector);
		DirectX::XMFLOAT3 allie_directoion = { 0.0f,0.0f,0.0f };
		DirectX::XMStoreFloat3(&allie_directoion, vector);
		travel_direction.x = move_velocity.x * (1.0f - metting_point_ratio) + allie_directoion.x * metting_point_ratio;
		travel_direction.y = move_velocity.y * (1.0f - metting_point_ratio) + allie_directoion.y * metting_point_ratio;
		travel_direction.z = move_velocity.z * (1.0f - metting_point_ratio) + allie_directoion.z * metting_point_ratio;
	}
	turn_velocity = travel_direction;
	//移動処理
	if (is_face_target && IsSpecifiedValueEqual(face_target_hash, face_target_value))
	{
		turn_velocity.x *= REVERSE;
		turn_velocity.y *= REVERSE;
		turn_velocity.z *= REVERSE;
	}
	UpdateMove(elapsed_time, travel_direction, turn_velocity);
}

//向く方向の設定
void WithdrawBehaviorComponent::SetFaceTargetCondition(const std::string& key_name, const int condition_value)
{
	face_target_hash = Blackboard::GetKeyId(key_name);
	face_target_value = condition_value;
	is_face_target = true;
}
