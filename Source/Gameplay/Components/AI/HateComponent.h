#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <unordered_map>

static constexpr uint32_t NOT_TARGET_ID = 0;		//非注目対象ID
static constexpr float DEFAULT_DECAY_RATE = 0.1f;	//初期ヘイト値
static constexpr float MIN_TIME = 0.0f;				//最小時間

//ヘイト管理
class HateComponent : public Component
{
public:
	//コンストラクタ
	HateComponent();

	//デストラクタ
	~HateComponent()override;

	//初期化処理
	void Initialize();

	//更新処理
	void Update(float elapsed_time)override;

	//描画処理
	void Render(ID3D11DeviceContext* context) {}

	//デバッグ描画処理
	void RenderGui()override;

	//JSON保存用変数登録
	void SetupSerialization(JsonSerializer* serializer)override;

	//GuiInspector専用のインスペクター項目登録
	void SetupInspector(GuiInspector* inspector)override;

private:
	//ヘイト減少量の算出
	float CalculateSecondRate(float limit, float time);

public:
	//ヘイト加算
	void AddHate(uint32_t target_id, float hate);

	//上限付きヘイト加算
	void AddCappedHate(uint32_t target_id, float elapsed_time);

	//指定した上限までヘイトを加算（上限以上なら何もしない）
	void AddCappedHate(uint32_t target_id, float elapsed_time, float limit);

	//最大ヘイト値ID取得
	uint32_t GetTopHateTargetId();

	//ヘイト対象が存在するか判定
	bool HasTarget()const;

	//ヘイトテーブルの取得
	const std::unordered_map<uint32_t, float>& GetHateTable()const;

	//指定IDのヘイト取得
	float GetFindHate(uint32_t id);

	//指定IDのヘイトを削除
	void RemoveHate(uint32_t target_id);

private:
	std::unordered_map<uint32_t, float> hate_table;		//ヘイトコンテナ
	float decay_rate;									//ヘイト値減衰量
	float limit_hate;									//ヘイト上限
	float remove_time;									//忘却時間
	float reach_limit_time;								//上限に達するまでの秒数

	uint32_t cached_top_hate_id = NOT_TARGET_ID;		//最大ヘイトを持つ対象のID
	uint32_t debug_top_hate_id;							//デバッグ用最大ヘイトID
	float debug_top_hate_value;							//デバッグ用最大ヘイト値
};

