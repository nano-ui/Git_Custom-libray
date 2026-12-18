#include "CombatComponent.h"
#include "Serialization\JsonSerializer.h"
#include <imgui.h>
#include <algorithm>

//コンストラクタ
CombatComponent::CombatComponent()
{
	SetComponentName(u8"戦闘");
	Initialize();
	attack_hit_registry = std::make_shared<AttackHitRegistry>();
}

//デストラクタ
CombatComponent::~CombatComponent() = default;

//初期化処理
void CombatComponent::Initialize()
{
	attack_power = 0.0f;
}

//更新処理
void CombatComponent::Update(float elapsed_time)
{

}

//Gui描画
void CombatComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::DragFloat(u8"攻撃力", &attack_power);
	}
}

//JSON保存用変数登録
void CombatComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"攻撃力", &attack_power, SerializeTarget::Detail);
}

//AttackHitRegistryの取得
std::shared_ptr<AttackHitRegistry> CombatComponent::GetAttackHitRegistry()
{
	return attack_hit_registry;
}
