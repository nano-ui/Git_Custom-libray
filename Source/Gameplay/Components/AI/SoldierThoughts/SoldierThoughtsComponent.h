#pragma once
#include "Gameplay\Components\Base\Component.h"
#include <memory>

class JsonSerializer;
class Blackboard;
class UtilityAIComponent;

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

public:


private:
	std::shared_ptr<Blackboard> blackboard;			//ブラックボード
	std::shared_ptr<UtilityAIComponent> utility_ai;	//ユーティリティAI
};

