#include "CircumventionBehaviorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Gameplay\Components\Movement\Move\CircularMove.h"

#include <imgui.h>

//コンストラクタ
CircumventionBehaviorComponent::CircumventionBehaviorComponent()
{
	SetComponentName(u8"円移動の振る舞い");
	Initialize();
	circular_move = std::make_unique<CircularMove>();
}

//デストラクタ
CircumventionBehaviorComponent::~CircumventionBehaviorComponent() = default;

//初期化処理
void CircumventionBehaviorComponent::Initialize()
{
	rotation_direction = 1;
	distance_traveled = 5.0f;
	correction_power = 1.0f;
}

//Gui処理
void CircumventionBehaviorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPPED = 0.1f;
		constexpr float MIN_LIMIT = 0.0f;
		ImGui::DragFloat(u8"回る距離", &distance_traveled, DRAG_SPPED, MIN_LIMIT);
		ImGui::DragFloat(u8"補正の強さ", &correction_power, DRAG_SPPED, MIN_LIMIT);
		ImGui::Text(u8"回る向き:%s", (rotation_direction == 1) ? u8"右回り" : u8"左回り");
	}
}

//JSON保存処理
void CircumventionBehaviorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"回る距離", &distance_traveled, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"補正の強さ", &correction_power, SerializeTarget::Detail);
}

//移動の振る舞いの開始
void CircumventionBehaviorComponent::OnBehaviorStart()
{

}

//移動の振る舞いの更新処理
void CircumventionBehaviorComponent::UpdateBehavior(float elapsed_time)
{

}
