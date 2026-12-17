#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>

class JsonSerializer;
class TransformComponent;
class TargetSelectorComponent;
class HealthComponent;

//戦闘シチュエーション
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

public:
	//自身の行列を設定
	void SetMyTransform(std::shared_ptr<TransformComponent> transform);

	//対象の設定
	void SetTargetSelector(std::shared_ptr<TargetSelectorComponent> selector);

	//対象の取得
	std::shared_ptr<TargetSelectorComponent> GetTargetSelector();

	//HealthComponentの設定
	void SetHealthComponent(std::shared_ptr<HealthComponent> health);

private:
	std::weak_ptr<TransformComponent> my_transform_component;			//自身の行列
	std::weak_ptr<TargetSelectorComponent> target_selector_component;	//対象の選択
	std::weak_ptr<HealthComponent> health_component;					//体力
};

