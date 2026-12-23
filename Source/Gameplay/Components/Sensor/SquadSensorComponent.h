#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <DirectXMath.h>
#include <memory>

class ShapeRenderer;
class JsonSerializer;
class TransformComponent;

class SquadSensorComponent : public Component
{
public:
	//コンストラクタ
	SquadSensorComponent();

	//デストラクタ
	~SquadSensorComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//デバッグ描画
	void RenderDebug(ShapeRenderer* renderer)override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//調べる半径を取得
	float GetCountingRadius()const;

	//メンバーの存在フラグの取得
	bool GetMemberFlag()const;

	//半径内のメンバーの数を取得
	int GetWithinRadiusMemberCount()const;

	//一番近いメンバーの座標の取得
	DirectX::XMFLOAT3 GetClosestMemberPosition()const;

	//TransformComponentの設定
	void SetMyTransform(std::shared_ptr<TransformComponent> transform);

private:
	std::weak_ptr<TransformComponent> my_transform_component;	//自身の座標

private:
	float counting_radius;						//調べる半径
	bool member_flag;							//メンバーの存在
	int within_radius_member_count;				//半径内のメンバーの数
	DirectX::XMFLOAT3 closest_member_position;	//一番近いメンバーの座標
};

