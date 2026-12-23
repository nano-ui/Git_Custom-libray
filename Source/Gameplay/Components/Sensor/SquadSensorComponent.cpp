#include "SquadSensorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Graphics\Renderers\ShapeRenderer.h"
#include "Gameplay\Components\Tactics\SquadManager.h"

#include <imgui.h>

namespace
{
	constexpr float DEFALUT_COUNTING_RADIUS = 10.0f;
}

//コンストラクタ
SquadSensorComponent::SquadSensorComponent()
{
	SetComponentName(u8"部隊の感覚器");
	counting_radius = DEFALUT_COUNTING_RADIUS;
	member_flag = false;
	within_radius_member_count = 0;
	closest_member_position = { 0.0f,0.0f,0.0f };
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
		ImGui::Text(u8"メンバーの存在:", (member_flag) ? "true" : "false");
	}
}

//デバッグ描画
void SquadSensorComponent::RenderDebug(ShapeRenderer* renderer)
{

}

//JSON保存
void SquadSensorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"調べる半径", &counting_radius, SerializeTarget::Detail);
}

//調べる半径を取得
float SquadSensorComponent::GetCountingRadius() const
{
	return counting_radius;
}

//メンバーの存在フラグの取得
bool SquadSensorComponent::GetMemberFlag() const
{
	return member_flag;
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

//TransformComponentの設定
void SquadSensorComponent::SetMyTransform(std::shared_ptr<TransformComponent> transform)
{
	my_transform_component = transform;
}