#include "AttackHitRegistry.h"

#include <algorithm>
#include <utility>

//コンストラクタ
AttackHitRegistry::AttackHitRegistry() = default;

//デストラクタ
AttackHitRegistry::~AttackHitRegistry() = default;

//登録できるか試す
bool AttackHitRegistry::TryRegister(const Collider* collider, uint32_t hit_id)
{
	//検索
	ColliderHitEntry* found_collider_hit_entry = FindCollider(collider);
	if (!found_collider_hit_entry)
	{
		ColliderHitEntry  new_entry = {};
		new_entry.collider = collider;
		entries.push_back(std::move(new_entry));
		found_collider_hit_entry = &entries.back();
	}
	//IDの検索
	auto id_found = std::find(
		found_collider_hit_entry->hit_ids.begin(),
		found_collider_hit_entry->hit_ids.end(),
		hit_id);
	if (id_found == found_collider_hit_entry->hit_ids.end())
	{
		found_collider_hit_entry->hit_ids.push_back(hit_id);
		return true;
	}
	return false;
}

//クリア
void AttackHitRegistry::Clear(const Collider* collider)
{
	ColliderHitEntry* hit_list = FindCollider(collider);
	if (!hit_list)return;
	hit_list->hit_ids.clear();
}

//すべてクリア
void AttackHitRegistry::ClearAll()
{
	entries.clear();
}

//キーで要素を探す
AttackHitRegistry::ColliderHitEntry* AttackHitRegistry::FindCollider(const Collider* collider)
{
	//検索
	auto found = std::find_if(entries.begin(), entries.end(),
		[collider](const ColliderHitEntry& entry)
		{
			return entry.collider == collider;
		}
	);
	if (found == entries.end())return nullptr;
	return &*found;
}