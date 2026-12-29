#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>

class Character;
class HateComponent;
class TransformComponent;
class JsonSerializer;
class GuiInspector;
class HealthComponent;
class SquadSensorComponent;

//対象選択
class TargetSelectorComponent : public Component
{
public:
	//コンストラクタ
	TargetSelectorComponent();

	//デストラクタ
	~TargetSelectorComponent()override;

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//Gui処理
	void RenderGui()override;

	//JSON保存用変数登録
	void SetupSerialization(JsonSerializer* serializer)override;

	//GuiInspector専用のインスペクター項目登録
	void SetupInspector(GuiInspector* inspector)override;

	//リセット
	void Reset();

public:
	//ヘイトコンポーネントを設定
	void SetHateComponent(std::shared_ptr<HateComponent> hate);

	//ヘイトコンポーネントの取得
	std::shared_ptr<HateComponent> GetHateComponent()const;

	//HealthComponentを取得
	std::shared_ptr<HealthComponent> GetHealthComponent()const;

	//行列コンポーネントを設定
	void SetTargetTransform(std::shared_ptr<TransformComponent> transform);

	//SquadSensorComponentを設定
	void SetSquadSensorComponent(std::shared_ptr<SquadSensorComponent> squad_sensor);

	//行列コンポーネントの取得
	std::shared_ptr<TransformComponent> GetTransformComponent()const;

	//IDを入れて、相手がいるかを返す
	bool IsTargetId(uint32_t& id)const;

	//狙っている相手を取得
	uint32_t GetTargetId()const;

	//対象が狙っている相手を取得
	std::shared_ptr<TargetSelectorComponent> GetPersonSubjectTargeting()const;

private:
	//ヘイト対象を検索して座標コンポーネントを取得
	std::shared_ptr<TransformComponent> SearchHateTarget(uint32_t search_id);

	//対象選択
	uint32_t SelectTarget();

private:
	std::weak_ptr<HateComponent> hate_component;				//ヘイトコンポーネント
	std::weak_ptr<TransformComponent> target_transform;			//対象の座標
	std::weak_ptr<HealthComponent> health_component;			//対象の体力
	std::weak_ptr<SquadSensorComponent> squad_sensor_component;	//部隊の感覚器

private:
	uint32_t target_id;			//対象のID
	float concentration_ratio;	//集中の割合
	float selection_interval;	//次に選び直すまでの残り時間
	float min_random_interval;	//最小ランダム間隔
	float max_random_interval;	//最大ランダム間隔
};

