#pragma once

#include <vector>
#include <cstdint>

struct Collider;

class AttackHitRegistry
{
private:
	//当たり判定の触れたリスト
	struct ColliderHitEntry
	{
		const Collider* collider;		//当たり判定
		std::vector<uint32_t> hit_list;	//触れたリスト

		ColliderHitEntry()
		{
			collider = nullptr;
		}
	};

public:
	//コンストラクタ
	AttackHitRegistry();

	//デストラクタ
	~AttackHitRegistry();

	//登録できるか試す
	bool TryRegister(const Collider* collider, uint32_t entry);

	//クリア
	void Clear(const Collider* collider);

	//すべてクリア
	void ClearAll();

private:
	//キーで要素を探す
	ColliderHitEntry* FindCollider(const Collider* collider);

private:
	std::vector<ColliderHitEntry > entries;	//当たり判定の触れたリスト

};

