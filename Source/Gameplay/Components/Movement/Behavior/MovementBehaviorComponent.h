#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>

class JsonSerializer;
class TransformComponent;
class TargetSelectorComponent;
class MovementComponent;

class MovementBehaviorComponent :public Component
{
public:
	//コンストラクタ
	MovementBehaviorComponent();

	//デストラクタ
	~MovementBehaviorComponent()override;

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override final;

	//Gui処理
	void RenderGui()override;

	//JSON保存処理
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//移動の振る舞いの更新処理
	virtual void UpdateBehavior(float elapsed_time) = 0;

protected:
	//対象の場所を取得できるか試す
	std::shared_ptr<TransformComponent> TryGetTargetLocation()const;

	//実際の移動処理
	void UpdateMove(float elapsed_time, float velocity_x, float velocity_z);

public:
	//TransformComponentの設定
	void SetTransformComponent(std::shared_ptr<TransformComponent> transform);

	//TargetSelectorComponentの設定
	void SetTargetSelectorComponent(std::shared_ptr<TargetSelectorComponent> target_selector);

	//MovementComponentの設定
	void SetMovementComponent(std::shared_ptr<MovementComponent> movement);

private:
	std::weak_ptr<TransformComponent> transform_component;				//行列部品
	std::weak_ptr<TargetSelectorComponent> target_selector_component;	//対象選択部品
	std::weak_ptr<MovementComponent> movement_component;				//移動部品
};

