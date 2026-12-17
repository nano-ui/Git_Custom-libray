#include "SituationBattleComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Utility\ConvertUtility.h"

#include <imgui.h>
#include <cmath>
#include <DirectXMath.h>

//コンストラクタ
SituationBattleComponent::SituationBattleComponent()
{

}

//デストラクタ
SituationBattleComponent::~SituationBattleComponent() = default;

//初期化
void SituationBattleComponent::Initialize()
{
	Component::Initialize();
}

//更新
void SituationBattleComponent::Update(float elapsed_time)
{

}

//Gui表示
void SituationBattleComponent::RenderGui()
{

}

//JSON保存
void SituationBattleComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
}

//背面度の算出
float SituationBattleComponent::CalculateBehindRatio()
{
	//ガード処理
	std::shared_ptr<TransformComponent> transform = my_transform_component.lock();
	std::shared_ptr<TargetSelectorComponent> selector = target_selector_component.lock();
	if (!transform || !selector)return 0.0f;
	std::shared_ptr<TransformComponent> target_transform = selector->GetTransformComponent();
	if (!target_transform)return 0.0f;

	//正面方向の取得
	DirectX::XMFLOAT3 forward = target_transform->GetForward();
	DirectX::XMVECTOR forward_vec = DirectX::XMLoadFloat3(&forward);
	forward_vec = DirectX::XMVectorSetY(forward_vec, 0.0f);
	forward_vec = DirectX::XMVector3Normalize(forward_vec);
	DirectX::XMFLOAT3 target_forward = { 0.0f,0.0f,0.0f };
	DirectX::XMStoreFloat3(&target_forward, forward_vec);

	//対象から自身の向きを算出
	DirectX::XMFLOAT3 my_pos = transform->GetPosition();
	my_pos.y = 0.0f;
	DirectX::XMFLOAT3 target_pos = target_transform->GetPosition();
	target_pos.y = 0.0f;
	float distance_x = my_pos.x - target_pos.x;
	float distance_z = my_pos.z - target_pos.z;
	float distance = (distance_x * distance_x) + (distance_z * distance_z);
	static constexpr float EPSILON = 1e-6f;
	if (distance <= EPSILON)return 0.0f;
	float inverse_distance = 1.0f / sqrtf(distance);
	float dir_x = inverse_distance * distance_x;
	float dir_z = inverse_distance * distance_z;

	//内積を算出
	float dot = (target_forward.x * dir_x) + (target_forward.z * dir_z);
	static constexpr float MIN_DOT = -1.0f;
	static constexpr float MAX_DOT = 1.0f;

	//変換
	return ConvertUtility::ConvertInverseNormalized(dot, MIN_DOT, MAX_DOT);
}

//体力の算出
float SituationBattleComponent::CalculateHelthRatio()
{
	std::shared_ptr<HealthComponent> helth = health_component.lock();
	if (!helth)return 0.0f;
	constexpr float MIN_HELTH = 0.0f;
	float max_helth = helth->GetMaxHealth();
	float current_helth = helth->GetHealth();
	return ConvertUtility::ConvertNormalized(current_helth, MIN_HELTH, max_helth);
}

//対象の体力の算出
float SituationBattleComponent::CalculateTargetHelthRatio()
{
	std::shared_ptr<TargetSelectorComponent> target_selector = target_selector_component.lock();
	if (!target_selector)return 0.0f;
	if (!target_selector->GetTransformComponent())return 0.0f;
	std::shared_ptr<HealthComponent> target_health = target_selector->GetHealthComponent();
	if (!target_health)return 0.0f;
	constexpr float MIN_HELTH = 0.0f;
	float max_helth = target_health->GetMaxHealth();
	float current_helth = target_health->GetHealth();
	return ConvertUtility::ConvertNormalized(current_helth, MIN_HELTH, max_helth);
}

//対象が存在するか
float SituationBattleComponent::IsTarget()
{
	std::shared_ptr<TargetSelectorComponent> selector = target_selector_component.lock();
	if (!selector)return 0.0f;
	std::shared_ptr<TransformComponent> transform = selector->GetTransformComponent();
	return (transform) ? 1.0f : 0.0f;
}

//自身の行列を設定
void SituationBattleComponent::SetMyTransform(std::shared_ptr<TransformComponent> transform)
{
	my_transform_component = transform;
}

//対象の設定
void SituationBattleComponent::SetTargetSelector(std::shared_ptr<TargetSelectorComponent> selector)
{
	target_selector_component = selector;
}

//対象の取得
std::shared_ptr<TargetSelectorComponent> SituationBattleComponent::GetTargetSelector()
{
	if (!target_selector_component.lock())return nullptr;
	return target_selector_component.lock();
}

//HealthComponentの設定
void SituationBattleComponent::SetHealthComponent(std::shared_ptr<HealthComponent> health)
{
	health_component = health;
}
