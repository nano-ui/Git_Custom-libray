#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <vector>
#include <cstdint>

class JsonSerializer;
class HitList;

struct Collider;

class CombatComponent :public Component
{
public:
	//コンストラクタ
	CombatComponent();

	//デストラクタ
	~CombatComponent()override;

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//Gui描画
	void RenderGui()override;

	//JSON保存用変数登録
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//登録済みの判定か確認
	bool TryRegisterHit(uint32_t attack_id);

public:
	//攻撃力の取得
	float GetAttackPower()const { return attack_power; }

	//攻撃力の設定
	void SetAttackPower(float power) { attack_power = power; }

private:
	float attack_power;						//攻撃力
	std::vector<uint32_t> current_hit_ids;	//今回の接触IDリスト
	std::vector<uint32_t> previous_hit_ids;	//前回の接触IDリスト
};

class HitList
{
public:
	//当たり判定の触れたリスト
	struct ColliderHitList
	{
		const Collider* collider;		//当たり判定
		std::vector<uint32_t> hit_list;	//触れたリスト

		ColliderHitList()
		{
			collider = nullptr;
		}
	};

public:
	//コンストラクタ
	HitList();

	//デストラクタ
	~HitList();

	//登録できるか試す
	bool TryRegister(const Collider* collider, uint32_t hit_id);

	//クリア
	void Clear(const Collider* collider);

	//すべてクリア
	void ClearAll();

private:
	//キーで要素を探す
	ColliderHitList* FindCollider(const Collider* collider);

private:
	std::vector<ColliderHitList> collider_hit_list;	//当たり判定の触れたリスト
};