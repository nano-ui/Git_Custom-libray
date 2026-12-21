#pragma once
#include "Gameplay\Components\Movement\Behavior\MovementBehaviorComponent.h"

#include <memory>

class CircularMove;
class LinearMove;
class JsonSerializer;

//回り込みの振る舞い
class CircumventionBehaviorComponent : public MovementBehaviorComponent
{
public:
	//コンストラクタ
	CircumventionBehaviorComponent();

	//デストラクタ
	~CircumventionBehaviorComponent()override;

	//初期化処理
	void Initialize()override;

	//Gui処理
	void RenderGui()override;

	//JSON保存処理
	void SetupSerialization(JsonSerializer* serializer)override;

	//移動の振る舞いの開始
	void OnBehaviorStart()override;

	//移動の振る舞いの更新処理
	void UpdateBehavior(float elapsed_time)override;

private:
	std::unique_ptr<CircularMove> circular_move;	//円移動
	std::unique_ptr<LinearMove> linear_move;		//直線移動

private:
	float rotation_direction;	//回る向き
	float orbit_radius;			//回る半径
	float correction_power;		//補正の強さ
};

