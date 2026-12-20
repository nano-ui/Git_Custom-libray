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

	//文字列をハッシュに変換して設定
	void SetActivationCondition(const std::string& key_name, const int condition_value)override;

private:
	std::unique_ptr<LinearMove> linear_move;	//直進移動

private:
	float limit_distance;	//制限距離
	uint32_t withdraw_hash;	//退避のハッシュ値
	int withdraw_value;		//退避の値
	bool is_widthdraw;		//退避フラグ
};

