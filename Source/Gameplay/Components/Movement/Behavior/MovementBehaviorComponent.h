#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <cstdint>
#include <memory>
#include <DirectXMath.h>

class JsonSerializer;
class TransformComponent;
class TargetSelectorComponent;
class MovementComponent;
class Blackboard;

//移動の部品箱
struct MovementBehaviorContext
{
	std::weak_ptr<TransformComponent> transform_component;				//行列部品
	std::weak_ptr<TargetSelectorComponent> target_selector_component;	//対象選択部品
	std::weak_ptr<MovementComponent> movement_component;				//移動部品
	std::weak_ptr<Blackboard> blackboard;								//ブラックボード
};

//動きの振る舞い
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
	//移動の振る舞いの開始
	virtual void OnBehaviorStart() {}

	//対象の位置を調べる
	bool TryGetTargetLocation(DirectX::XMFLOAT3& position, float& distance_sq);

	//移動処理
	void UpdateMove(float elapsed_time, DirectX::XMFLOAT3 move_velocity, DirectX::XMFLOAT3 turn_direction);

	//停止処理
	void StopMove();

	//指定の値を等しいか判定
	bool IsSpecifiedValueEqual(uint32_t hash, int compare_value);

public:
	//移動の道具箱の設定
	void SetMovementBehaviorContext(const MovementBehaviorContext& context);

	//文字列をハッシュに変換して設定
	void SetActivationCondition(const std::string& key_name, const int condition_value);

protected:
	//TransformComponentの取得
	std::shared_ptr<TransformComponent> GetTransformComponent()const;

	//TargetSelectorComponentの取得
	std::shared_ptr<TargetSelectorComponent> GetTargetSelectorComponent()const;

	//MovementComponentの取得
	std::shared_ptr<MovementComponent> GetMovementComponent()const;

	//Blackboardの取得
	std::shared_ptr<Blackboard> GetBlackboard()const;

private:
	MovementBehaviorContext movement_behavior_context;					//移動の部品箱

private:
	uint32_t hash_key;		//鍵
	int value;				//値
	bool is_setting;		//設定フラグ
	bool was_running;		//前回の動き

protected:
	static constexpr int MISMATCHED_VALUES = -1;	//どの条件とも一致しない
};

