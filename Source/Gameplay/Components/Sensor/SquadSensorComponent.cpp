#include "SquadSensorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Graphics\Renderers\ShapeRenderer.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\Tactics\SquadManager.h"

#include <imgui.h>
#include <cfloat>
#include <vector>

namespace
{
	constexpr float DEFAULT_COUNTING_RADIUS = 10.0f;
	constexpr int MIN_MEMBERS = 0;	//重心を計算するのに必要な人数
}

//コンストラクタ
SquadSensorComponent::SquadSensorComponent()
{
	SetComponentName(u8"部隊の感覚器");
	counting_radius = DEFAULT_COUNTING_RADIUS;
	has_member = false;
	within_radius_member_count = 0;
	closest_member_position = { 0.0f,0.0f,0.0f };
	members_center = { 0.0f,0.0f,0.0f };
	object_id = UINT32_MAX;
	squad_id = UINT32_MAX;
	target_same_count = 0;
}

//デストラクタ
SquadSensorComponent::~SquadSensorComponent() = default;

//初期化
void SquadSensorComponent::Initialize()
{

}

//更新
void SquadSensorComponent::Update(float elapsed_time)
{
	//リセット
	within_radius_member_count = 0;
	has_member = false;
	target_list.clear();
	float closest_distance = FLT_MAX;
	DirectX::XMFLOAT3 add_position = { 0.0f,0.0f,0.0f };
	//ガード処理
	std::shared_ptr<TransformComponent> my_transform = my_transform_component.lock();
	if (!my_transform)return;
	//ループの準備
	DirectX::XMFLOAT3 my_position = my_transform->GetPosition();
	float radius_sq = counting_radius * counting_radius;
	const std::vector<GameObject*>& squad_list = SquadManager::Instance().GetSquadMembers(squad_id);
	//部隊の一覧をループ
	for (size_t member = 0; member < squad_list.size(); ++member)
	{
		//自身を飛ばす
		if (object_id == squad_list[member]->GetObjectId())continue;
		std::shared_ptr<TargetSelectorComponent> target_selector = target_selector_component.lock();
		if (target_selector)
		{
			//ガード処理
			std::shared_ptr<TargetSelectorComponent> member_target_selector = squad_list[member]->GetComponent<TargetSelectorComponent>();
			if (member_target_selector)
			{
				uint32_t target_id = member_target_selector->GetTargetId();
				if (target_id != NOT_TARGET_ID)
				{
					constexpr int ADD_TARGET = 1;
					target_list[target_id] += ADD_TARGET;
				}
			}
		}
		//TransformComponentの取得
		std::shared_ptr<TransformComponent> member_transform = squad_list[member]->GetComponent<TransformComponent>();
		if (!member_transform)continue;
		//距離の2乗を算出
		has_member = true;
		DirectX::XMFLOAT3 member_position = member_transform->GetPosition();
		member_position.y = my_position.y;
		float distance_x = member_position.x - my_position.x;
		float distance_z = member_position.z - my_position.z;
		float distance_sq = (distance_x * distance_x) + (distance_z * distance_z);
		//半径内なら数える
		if (distance_sq <= radius_sq)
		{
			within_radius_member_count++;
			add_position.x += member_position.x;
			add_position.y += member_position.y;
			add_position.z += member_position.z;
		}
		//一番近いメンバーを更新
		if (closest_distance > distance_sq)
		{
			closest_distance = distance_sq;
			closest_member_position = member_position;
		}
	}
	//重心の算出
	if (within_radius_member_count > MIN_MEMBERS)
	{
		members_center.x = add_position.x / within_radius_member_count;
		members_center.y = add_position.y / within_radius_member_count;
		members_center.z = add_position.z / within_radius_member_count;
	}
}

//Gui表示
void SquadSensorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float LIMIT_MIN = 0.0f;
		ImGui::DragFloat(u8"調べる半径", &counting_radius, DRAG_SPEED, LIMIT_MIN);
		ImGui::Text(u8"半径内のメンバーの数:%d", within_radius_member_count);
		ImGui::Text(u8"半径内のメンバーの重心:%.2f,%.2f,%.2f", members_center.x, members_center.y, members_center.z);
		ImGui::Text(u8"メンバーの存在:%s", (has_member) ? "true" : "false");
		if (ImGui::TreeNode(u8"狙う人数"))
		{
			for (const auto [id, number] : target_list)
			{
				ImGui::Text(u8"敵ID %zu:%d人", id, number);
			}
		}
	}
}

//デバッグ描画
void SquadSensorComponent::RenderDebug(ShapeRenderer* renderer)
{
	if (!renderer)return;
	constexpr DirectX::XMFLOAT4 color = { 0.7f,0.9f,0.3f,1.0f };
	constexpr float sphere_radius = 1.0f;
	if (within_radius_member_count > MIN_MEMBERS)
	{
		renderer->DrawSphere(members_center, sphere_radius, color);
	}
	else if(has_member)
	{
		renderer->DrawSphere(closest_member_position, sphere_radius, color);
	}
	constexpr float height = 2.0f;
	std::shared_ptr<TransformComponent> my_transfomrm = my_transform_component.lock();
	if (!my_transfomrm)return;
	DirectX::XMFLOAT4 rotation = my_transfomrm->GetQuaternion();
	DirectX::XMFLOAT3 my_position = my_transfomrm->GetPosition();
	renderer->DrawCylinder(my_position, rotation, counting_radius, height, color);
}

//JSON保存
void SquadSensorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"調べる半径", &counting_radius, SerializeTarget::Detail);
}

//敵IDごとの狙う人数を算出
void SquadSensorComponent::CalculateTargetSameCount(uint32_t target_id)
{

}

//調べる半径を取得
float SquadSensorComponent::GetCountingRadius() const
{
	return counting_radius;
}

//メンバーの存在を取得
bool SquadSensorComponent::HasMember() const
{
	return has_member;
}

//半径内のメンバーの数を取得
int SquadSensorComponent::GetWithinRadiusMemberCount() const
{
	return within_radius_member_count;
}

//一番近いメンバーの座標の取得
DirectX::XMFLOAT3 SquadSensorComponent::GetClosestMemberPosition() const
{
	return closest_member_position;
}

//半径内のメンバーの重心を取得
DirectX::XMFLOAT3 SquadSensorComponent::GetCenterMassMembers() const
{
	return members_center;
}

//オブジェクトIDの取得
uint32_t SquadSensorComponent::GetObjectId()const
{
	return object_id;
}

//部隊IDの取得
uint32_t SquadSensorComponent::GetSquadId() const
{
	return squad_id;
}

//部隊の隊員数を取得
size_t SquadSensorComponent::GetMemberCount() const
{
	return SquadManager::Instance().GetSquadMembers(squad_id).size();
}

//同じ対象を狙っている数を取得
int SquadSensorComponent::GetTargetSameCount() const
{
	return target_same_count;
}

//オブジェクトIDの設定
void SquadSensorComponent::SetObjectId(uint32_t id)
{
	object_id = id;
}

//部隊IDの設定
void SquadSensorComponent::SetSquadId(uint32_t id)
{
	squad_id = id;
}

//TransformComponentの設定
void SquadSensorComponent::SetMyTransform(std::shared_ptr<TransformComponent> transform)
{
	my_transform_component = transform;
}

//HateComponentの設定
void SquadSensorComponent::SetHateComponent(std::shared_ptr<HateComponent> hate)
{
	hate_component = hate;
}

//TargetSelectorComponentの設定s
void SquadSensorComponent::SetTargetSelectorComponent(std::shared_ptr<TargetSelectorComponent> target_selector)
{
	target_selector_component = target_selector;
}
