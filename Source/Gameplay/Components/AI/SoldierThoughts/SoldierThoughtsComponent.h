#pragma once
#include "Gameplay\Components\Base\Component.h"
#include <memory>

class JsonSerializer;
class Blackboard;
class UtilityAIComponent;
class HealthComponent;

class SoldierThoughtsComponent : public Component
{
public:
	//コンストラクタ
	SoldierThoughtsComponent();

	//デストラクタ
	~SoldierThoughtsComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

private:
	//思考の枠組みの設定
	void SetupThoughts();

public:
	//HealthComponentの設定
	void SetHealthComponent(std::shared_ptr<HealthComponent> health_component);

private:
	std::shared_ptr<Blackboard> blackboard;			//ブラックボード
	std::shared_ptr<UtilityAIComponent> utility_ai;	//ユーティリティAI
	std::weak_ptr<HealthComponent> health;			//体力
};

