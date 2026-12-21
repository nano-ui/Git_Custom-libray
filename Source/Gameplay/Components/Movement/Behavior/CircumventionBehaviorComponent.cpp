#include "CircumventionBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\Movement\Move\LinearMove.h"
#include "Gameplay\Components\Movement\Move\CircularMove.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"

#include <imgui.h>

namespace
{
	constexpr float ROTATION_DIRECTION_RIGHT = 1.0f;	//右回りの方向
	constexpr float ROTATION_DIRECTION_LEFT = -1.0f;	//左回りの方向
	constexpr float DEFALUT_ORBIT_RADIUS = 5.0f;		//初期の回る半径
	constexpr float DEFALUT_CORRECTION_POWER = 1.0f;	//初期の補正の強さ
}

//コンストラクタ
CircumventionBehaviorComponent::CircumventionBehaviorComponent()
{
	SetComponentName(u8"回り込みの振る舞い");
	Initialize();
	circular_move = std::make_unique<CircularMove>();
	linear_move = std::make_unique<LinearMove>();
}

//デストラクタ
CircumventionBehaviorComponent::~CircumventionBehaviorComponent() = default;

//初期化処理
void CircumventionBehaviorComponent::Initialize()
{
	rotation_direction = ROTATION_DIRECTION_RIGHT;
	orbit_radius = DEFALUT_ORBIT_RADIUS;
	correction_power = DEFALUT_CORRECTION_POWER;
}

//Gui処理
void CircumventionBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPPED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		ImGui::DragFloat(u8"回る半径", &orbit_radius, DRAG_SPPED, MIN_LIMIT);
		ImGui::DragFloat(u8"補正の強さ", &correction_power, DRAG_SPPED, MIN_LIMIT);
		ImGui::Text(u8"回る向き:%s", (rotation_direction == 1) ? u8"右回り" : u8"左回り");
	}
}

//JSON保存処理
void CircumventionBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"回る半径", &orbit_radius, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"補正の強さ", &correction_power, SerializeTarget::Detail);
}

//移動の振る舞いの開始
void CircumventionBehaviorComponent::OnBehaviorStart()
{
	//ポインタの取得
	std::shared_ptr<TargetSelectorComponent> target_selector = GetTargetSelectorComponent();
	if (!target_selector)return;
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return;
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	if (!my_transform)return;
	//対象の正面方向を取得
	DirectX::XMFLOAT3 target_forward = target_transform->GetForward();
	//対象との向きを算出
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	DirectX::XMFLOAT3 target_position = target_transform->GetPosition();
	DirectX::XMFLOAT3 direction = { 0.0f,0.0f,0.0f };
	direction.x = target_position.x - my_position.x;
	direction.z = target_position.z - my_position.z;
	//外積のY成分を算出
	float dot_y = target_forward.x * direction.x - target_forward.z * direction.z;
	//符号で回る方向を決定
	rotation_direction = (dot_y > 0) ? ROTATION_DIRECTION_RIGHT : ROTATION_DIRECTION_LEFT;
}

//移動の振る舞いの更新処理
void CircumventionBehaviorComponent::UpdateBehavior(float elapsed_time)
{
	DirectX::XMFLOAT3 target_position = { 0.0f,0.0f,0.0f };
	float distance_sq = 0.0f;
	std::shared_ptr<MovementComponent> movement = GetMovementComponent();
	if (!TryGetTargetLocation(target_position, distance_sq))
	{
		if (movement)
		{
			constexpr float STOP_VELOCITY = 0.0f;
			movement->Move(STOP_VELOCITY, STOP_VELOCITY);
		}
		return;
	}
	std::shared_ptr<TransformComponent> my_transform = GetTransformComponent();
	if (!my_transform)return;
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	float max_speed = movement->GetMaxSpeed();
	DirectX::XMFLOAT3 velocity = circular_move->UpdateCircular(
		my_position,
		target_position,
		max_speed,
		rotation_direction,
		orbit_radius,
		correction_power
	);
	constexpr float REVARS = -1.0f;
	DirectX::XMFLOAT3 turn_velocity = { 0.0f,0.0f,0.0f };
	std::shared_ptr<TargetSelectorComponent> target_selector = GetTargetSelectorComponent();
	if (!target_selector)return;
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return;
	turn_velocity.x = target_position.x - my_position.x;
	turn_velocity.y = target_position.y - my_position.y;
	turn_velocity.z = target_position.z - my_position.z;
	UpdateMove(elapsed_time, velocity, turn_velocity);
}
