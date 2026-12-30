#pragma once
#include "Character.h"

#include <DirectXMath.h>
#include "memory.h"

class HateComponent;
class VisionSensorComponent;
class PerceptionComponent;
class TargetSelectorComponent;
class UtilityAIComponent;
class SoldierThoughtsComponent;
class SituationBattleComponent;
class MovementBehaviorComponent;
class SquadSensorComponent;
class HearsayComponent;
class OverheadTextComponent;

class LinearMove;

//味方クラス
class Allie : public Character
{
public:
	//コンストラクタ
	Allie();

	//デストラクタ
	~Allie()override;

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//衝突処理
	void OnCollisionHit(const CollisionResult& result)override;

	//描画処理
	void Render(ID3D11DeviceContext* context)override;

	//デバッグ描画
	void RenderDebug(ShapeRenderer* renderer)override;

	// シリアライズ登録
	void SetupSerialization() override;

	//インスペクター登録
	void SetupInspector() override;

	//コンポーネントの設定
	void SetupComponent()override;

	//ブラックボードに登録・初期化
	void SetupBlackboard()override;

	//アニメーション終了イベント
	void OnAnimationEnd(uint32_t state_key) override;

public:
	//目標座標の設定
	void SetTargetPosition(DirectX::XMFLOAT3 pos) { target_position = pos; }

	//目標座標の取得
	DirectX::XMFLOAT3 GetTargetPosition()const { return target_position; }

	//目標フラグの設定
	void SetHasTarget(bool target) { has_target = target; }

	//目標フラグの取得
	bool GetHasTarget()const { return has_target; }

private:
	//目標地点に向けて進む
	void MoveTarget(float elapsed_time);

	//対象の位置を調べる
	bool TryGetTargetLocation(DirectX::XMFLOAT3& position, float& distance_sq);

	//移動処理
	void UpdateMove(float elapsed_time, DirectX::XMFLOAT3 move_velocity, DirectX::XMFLOAT3 turn_direction);

protected:
	//デフォルトパスの取得
	std::string GetDefaultModelPath()const override;

	//接地時イベント
	void OnLanding()override;

	//被弾時イベント
	void OnDamage(uint32_t attacker_id, float hate)override;

	//死亡時イベント
	void OnDead()override;

private:
	std::weak_ptr<TransformComponent> target_transform;				//対象の座標
	std::shared_ptr<VisionSensorComponent> vision_sensor;			//視界
	std::shared_ptr<PerceptionComponent> perception;				//知覚管理
	std::shared_ptr<TargetSelectorComponent> target_selector;		//対象選択
	std::shared_ptr<UtilityAIComponent> utility_ai;					//ユーティリティAI
	std::shared_ptr<SoldierThoughtsComponent> solder_thoughts;		//兵士の思考
	std::shared_ptr<SituationBattleComponent> battle_situation;		//戦闘場面
	std::shared_ptr<SquadSensorComponent> squad_sensor;				//部隊の感覚器
	std::shared_ptr<HateComponent> hate_component;					//ヘイト
	std::shared_ptr<MovementBehaviorComponent> movement_behavior;	//移動の振る舞い
	std::shared_ptr<HearsayComponent> hearsay_component;			//情報伝聞部品
	std::shared_ptr<OverheadTextComponent> overhead_text;			//頭上の表示
	std::unique_ptr<LinearMove> linear_move;						//直線移動

private:
	DirectX::XMFLOAT3 target_position;	//目標座標
	bool has_target;					//目標フラグ
	float stop_distance;				//停止距離
};