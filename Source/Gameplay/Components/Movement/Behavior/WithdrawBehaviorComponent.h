#pragma once
#include "Gameplay\Components\Movement\Behavior\MovementBehaviorComponent.h"

#include <memory>
#include <cstdint>

class JsonSerializer;
class LinearMove;

//退避の振る舞い
class WithdrawBehaviorComponent : public MovementBehaviorComponent
{
public:
	//コンストラクタ
	WithdrawBehaviorComponent();

	//デストラクタ
	~WithdrawBehaviorComponent();

	//初期化処理
	void Initialize()override;

	//Gui処理
	void RenderGui()override;

	//JSON保存処理
	void SetupSerialization(JsonSerializer* serializer)override;

	//移動の振る舞いの更新処理
	void UpdateBehavior(float elapsed_time)override;

public:
	//向く方向の設定
	void SetFaceTargetCondition(const std::string& key_name, const int condition_value);

	//合流先の存在フラグのキーを設定
	void SetHasmeetingPoint(const std::string& key_name);

	//合流先の座標のキーを設定
	void SetmeetingPointPosition(const std::string& key_name);

private:
	std::unique_ptr<LinearMove> linear_move;	//直進移動

private:
	float limit_distance;		//制限距離
	uint32_t face_target_hash;	//向く方向のハッシュ値
	int face_target_value;		//向く方向の値
	bool is_face_target;		//向く方向のフラグ
	uint32_t has_meeting_point_hash;		//合流先の存在フラグのハッシュ値
	uint32_t meeting_point_position_hash;	//合流先の座標のハッシュ値
	bool has_meeting_point;					//合流先があるか
	float meeting_point_ratio;				//合流の割合
};

