#include "SituationBattleComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Utility\ConvertUtility.h"

#include <imgui.h>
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

}

//背面度の算出
float SituationBattleComponent::CalculatingBackingRatio()
{
	//ガード処理
	std::shared_ptr<TransformComponent> transform = my_transform_component.lock();
	std::shared_ptr<TargetSelectorComponent> selector = target_selector_component.lock();
	if (!transform || !selector)return 0.0f;
	std::shared_ptr<TransformComponent> target_transform = selector->GetTransformComponent();
	if (!target_transform)return 0.0f;

	//正面方向の取得
	DirectX::XMFLOAT3 target_foward = target_transform->GetForward();
	target_foward.y = 0.0f;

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
	float invarstd_distance = 1.0f / sqrtf(distance);
	float dir_x = invarstd_distance * distance_x;
	float dir_z = invarstd_distance * distance_z;

	//内積を算出
	float dot = (target_foward.x * dir_x) + (target_foward.z * dir_z);
	static constexpr float MIN_DOT = -1.0f;
	static constexpr float MAX_DOT = 1.0f;

	//変換
	return ConvertUtility::ConvertInverseNormalized(dot, MIN_DOT, MAX_DOT);
}

//自身の行列を設定
void SituationBattleComponent::SetMyTransform(std::shared_ptr<TransformComponent> transform)
{
	my_transform_component = transform;
}

//対象の行列を設定
void SituationBattleComponent::SetTargetSelector(std::shared_ptr<TargetSelectorComponent> selector)
{
	target_selector_component = selector;
}