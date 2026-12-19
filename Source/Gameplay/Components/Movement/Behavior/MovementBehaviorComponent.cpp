#include "MovementBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"

#include <imgui.h>

//コンストラクタ
MovementBehaviorComponent::MovementBehaviorComponent() = default;

//デストラクタ
MovementBehaviorComponent::~MovementBehaviorComponent() = default;

//初期化処理
void MovementBehaviorComponent::Initialize()
{

}

//更新処理
void MovementBehaviorComponent::Update(float elapsed_time)
{
	//ガード処理
	std::shared_ptr<TransformComponent> my_transform = transform_component.lock();
	std::shared_ptr<TargetSelectorComponent> target_selector = target_selector_component.lock();
	std::shared_ptr<MovementComponent> movement = movement_component.lock();
	if (!my_transform || !target_selector || !movement)return;

	//移動方法の処理
	UpdateBehavior(elapsed_time);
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
std::shared_ptr<TransformComponent> MovementBehaviorComponent::TryGetTargetLocation()const
{
	std::shared_ptr<TargetSelectorComponent> target_selector = target_selector_component.lock();
	if (!target_selector)return nullptr;
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return nullptr;
	return target_transform;
}

//実際の移動処理
void MovementBehaviorComponent::UpdateMove(float elapsed_time, float velocity_x, float velocity_z)
{
	std::shared_ptr<MovementComponent> movement = movement_component.lock();
	if (!movement)return;
	movement->Move(velocity_x, velocity_z);
	movement->Turn(elapsed_time, velocity_x, velocity_z);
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
