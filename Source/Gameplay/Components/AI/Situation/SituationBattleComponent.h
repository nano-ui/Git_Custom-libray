#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <cstdint>
#include <memory>
#include <vector>

class JsonSerializer;
class ShapeRenderer;
class TransformComponent;
class TargetSelectorComponent;
class HealthComponent;
class SquadSensorComponent;

//戦闘の各状態をスコア化
class SituationBattleComponent : public Component
{
public:
	//コンストラクタ
	SituationBattleComponent();

	//デストラクタ
	~SituationBattleComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//デバッグ描画
	void RenderDebug(ShapeRenderer* renderer)override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//背面度の算出
	float CalculateBehindRatio();

	//体力の算出
	float CalculateHelthRatio();
	
	//対象の体力の算出
	float CalculateTargetHelthRatio();

	//対象が存在するか
	float IsTarget();

	//味方が存在するか
	float IsPresenceAllies();

	//周囲の味方の割合の算出
	float CalculatePercentageAlliesVicinity();

	//対象に狙われているか
	float IsBeginTargeted();

public:
	//自身の行列を設定
	void SetMyTransform(std::shared_ptr<TransformComponent> transform);

	//対象の設定
	void SetTargetSelector(std::shared_ptr<TargetSelectorComponent> selector);

	//HealthComponentの設定
	void SetHealthComponent(std::shared_ptr<HealthComponent> health);

	//SquadSensorComponentの設定
	void SetSquadSensorComponent(std::shared_ptr<SquadSensorComponent> squad_sensor);

	//自身のIDを設定
	void SetMyId(uint32_t id);

public:
	//対象の取得
	std::shared_ptr<TargetSelectorComponent> GetTargetSelector();

private:
	std::weak_ptr<TransformComponent> my_transform_component;			//自身の行列
	std::weak_ptr<TargetSelectorComponent> target_selector_component;	//対象の選択
	std::weak_ptr<HealthComponent> health_component;					//体力
	std::weak_ptr<SquadSensorComponent> squad_sensor_component;			//部隊の感覚器

private:
	uint32_t my_id;		//自身のID
	int perfect_count;	//満点の人数
};

