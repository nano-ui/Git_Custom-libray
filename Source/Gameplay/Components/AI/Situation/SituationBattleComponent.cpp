#include "SituationBattleComponent.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Graphics\Renderers\ShapeRenderer.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Gameplay\Components\Tactics\SquadManager.h"
#include "Utility\ConvertUtility.h"

#include <imgui.h>
#include <cmath>
#include <DirectXMath.h>

namespace
{
	constexpr float DEFAULT_COUNTING_ALLIES_RADIUS = 10.0f;
	constexpr int DEFAULT_PERFECT_COUNT = 5;
}

//コンストラクタ
SituationBattleComponent::SituationBattleComponent()
{
	object_id = UINT32_MAX;
	squad_id = UINT32_MAX;
	counting_allies_radius = DEFAULT_COUNTING_ALLIES_RADIUS;
	perfect_count = DEFAULT_PERFECT_COUNT;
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
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float FLOAT_DRAG_SPEED = 0.1f;
		constexpr float INT_DRAG_SPEED = 1.0f;
		constexpr float MIN_LIMIT = 0.0f;
		constexpr int MIN_MENBER_COUNT = 1;
		ImGui::DragFloat(u8"味方を数える半径", &counting_allies_radius, FLOAT_DRAG_SPEED, MIN_LIMIT);
		ImGui::DragInt(u8"満点の人数", &perfect_count, INT_DRAG_SPEED, MIN_MENBER_COUNT);
	}
}

//デバッグ描画
void SituationBattleComponent::RenderDebug(ShapeRenderer* renderer)
{
	if (!renderer)return;
	std::shared_ptr<TransformComponent> transform = my_transform_component.lock();
	if (!transform)return;
	DirectX::XMFLOAT3 position = transform->GetPosition();
	DirectX::XMFLOAT4 rotation = transform->GetQuaternion();
	DirectX::XMFLOAT4 color = { 0.3f,0.6f,0.8f,1.0f };
	float height = 1.0f;
	renderer->DrawCylinder(position, rotation, counting_allies_radius, height, color, ShapeDrawMode::Wireframe);
}

//JSON保存
void SituationBattleComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"味方を数える半径", &counting_allies_radius, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"満点の人数", &perfect_count, SerializeTarget::Detail);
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

//味方が存在するか
float SituationBattleComponent::IsPresenceAllies()
{
	//味方メンバーから自身のID以外を探す
	const std::vector<GameObject*>& squad_objects = SquadManager::Instance().GetSquadMembers(squad_id);
	for (size_t obj = 0; obj < squad_objects.size(); ++obj)
	{
		if (object_id != squad_objects[obj]->GetObjectId())
		{
			return 1.0f;
		}
	}
	return 0.0f;
}

//周囲の味方の割合の算出
float SituationBattleComponent::CalculatePercentageAlliesVicinity()
{
	//変数の用意
	int within_range_count = 0;
	float radius_distance = counting_allies_radius * counting_allies_radius;
	const std::vector<GameObject*>& squad_objects = SquadManager::Instance().GetSquadMembers(squad_id);
	std::shared_ptr<TransformComponent> my_transform = my_transform_component.lock();
	if (!my_transform)return 0.0f;
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	//部隊員数内で巡回
	for (size_t obj = 0; obj < squad_objects.size(); ++obj)
	{
		//ガード処理
		if (object_id == squad_objects[obj]->GetObjectId())continue;
		std::shared_ptr<TransformComponent> allie_transform = squad_objects[obj]->GetComponent<TransformComponent>();
		if (!allie_transform)continue;
		//距離の算出
		DirectX::XMFLOAT3 allie_position = allie_transform->GetPosition();
		DirectX::XMFLOAT3 distance = { 0.0f,0.0f,0.0f };
		distance.x = allie_position.x - my_position.x;
		distance.z = allie_position.z - my_position.z;
		float allie_distance = (distance.x * distance.x) + (distance.z * distance.z);
		//範囲内にいるか確認
		if (radius_distance >= allie_distance)within_range_count++;
	}
	//スコアの算出
	constexpr float MIN_COUNT = 0.0f;		//最小スコア
	constexpr float MAX_COUNT = 1.0f;		//最大スコア
	constexpr float MY_SELF = 1.0f;			//自分の分
	constexpr float MIN_SQUAD_COUNT = 1.0f;	//割合を計算できる最少人数
	float max_squad_count = static_cast<float>(squad_objects.size()) - MY_SELF;
	if (max_squad_count < MIN_SQUAD_COUNT)return 0.0f;
	float max_count = within_range_count / perfect_count;
	max_count = std::clamp(max_count, MIN_COUNT, MAX_COUNT);
	return ConvertUtility::ConvertNormalized(static_cast<float>(within_range_count), MIN_COUNT, max_count);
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

//オブジェクトIDを設定
void SituationBattleComponent::SetObjectId(uint32_t id)
{
	object_id = id;
}

//部隊IDを設定
void SituationBattleComponent::SetSquadId(uint32_t id)
{
	squad_id = id;
}
