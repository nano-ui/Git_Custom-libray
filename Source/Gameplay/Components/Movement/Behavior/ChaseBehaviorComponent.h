#pragma once
#include "Gameplay\Components\Movement\Behavior\MovementBehaviorComponent.h"

#include <memory>

class JsonSerializer;
class LinearMove;

//直進移動の振る舞い
class ChaseBehaviorComponent : public MovementBehaviorComponent
{
public:
	//コンストラクタ
	ChaseBehaviorComponent();

	//デストラクタ
	~ChaseBehaviorComponent()override;

	//初期化処理
	void Initialize()override;

	//Gui処理
	void RenderGui()override;

	//JSON保存処理
	void SetupSerialization(JsonSerializer* serializer)override;

	//移動の振る舞いの更新処理
	void UpdateBehavior(float elapsed_time)override;

private:
	std::unique_ptr<LinearMove> linear_move;	//直進移動

private:
	float stop_distance;	//停止距離
};

