#include "CombatComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"
#include <imgui.h>
#include <algorithm>

//コンストラクタ
CombatComponent::CombatComponent()
{
	SetComponentName(u8"戦闘");
	Initialize();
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
	previous_hit_ids = std::move(current_hit_ids);
	current_hit_ids.clear();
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

//登録済みの判定か確認
bool CombatComponent::TryRegisterHit(uint32_t attack_id)
{
	const auto current_found = std::find(current_hit_ids.begin(), current_hit_ids.end(), attack_id);
	if (current_found != current_hit_ids.end())
	{
		return false;
	}
	current_hit_ids.push_back(attack_id);
	const auto previous_found = std::find(previous_hit_ids.begin(), previous_hit_ids.end(), attack_id);
	if (previous_found == previous_hit_ids.end())return true;
	return false;
}

//コンストラクタ
HitList::HitList() = default;

//デストラクタ
HitList::~HitList() = default;

//登録できるか試す
bool HitList::TryRegister(const Collider* collider, uint32_t hit_id)
{
	//検索
	auto found = std::find_if(collider_hit_list.begin(), collider_hit_list.end(),
		[collider](const ColliderHitList& entry)
		{
			return entry.collider == collider;
		}
	);
	if (found == collider_hit_list.end())
	{
		ColliderHitList new_hit_list = {};
		new_hit_list.collider = collider;
		new_hit_list.hit_list = {};
		collider_hit_list.push_back(new_hit_list);
	}
	//IDの検索
	auto id_found = std::find(
		collider_hit_list.begin()->hit_list.begin(),
		collider_hit_list.end()->hit_list.end(),
		hit_id);
	if (id_found == collider_hit_list.end()->hit_list.end())
	{
		collider_hit_list.back().hit_list.push_back(hit_id);
		return true;
	}
	return false;
}

//クリア
void HitList::Clear(const Collider* collider)
{
	//検索
	auto found = std::find_if(collider_hit_list.begin(), collider_hit_list.end(),
		[collider](const ColliderHitList& entry)
		{
			return entry.collider == collider;
		}
	);
	if (found == collider_hit_list.end())
	{
		LOG_WARNING({ u8"検索" }, u8"登録してない判定を探しています");
		return;
	}
	found->collider = nullptr;
	found->hit_list.clear();
}

//すべてクリア
void HitList::ClearAll()
{
	collider_hit_list.clear();
}
