#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <DirectXMath.h>
#include <memory>
#include <cstdint>
#include <string>

class ShapeRenderer;
class JsonSerializer;
class TransformComponent;

inline std::string has_metting_point_key = u8"合流先";
inline std::string metting_point_position_key = u8"合流先の座標";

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

	//メンバーの存在を取得
	bool HasMember()const;

	//半径内のメンバーの数を取得
	int GetWithinRadiusMemberCount()const;

	//一番近いメンバーの座標の取得
	DirectX::XMFLOAT3 GetClosestMemberPosition()const;

	//半径内のメンバーの重心を取得
	DirectX::XMFLOAT3 GetCenterMassMembers()const;

	//オブジェクトIDの取得
	uint32_t GetObjectId()const;

	//部隊IDの取得
	uint32_t GetSquadId()const;

	//部隊の隊員数を取得
	size_t GetMemberCount()const;

	//オブジェクトIDの設定
	void SetObjectId(uint32_t id);

	//部隊IDの設定
	void SetSquadId(uint32_t id);

	//TransformComponentの設定
	void SetMyTransform(std::shared_ptr<TransformComponent> transform);

private:
	std::weak_ptr<TransformComponent> my_transform_component;	//自身の行列

private:
	uint32_t object_id;								//オブジェクトID
	uint32_t squad_id;								//部隊ID
	float counting_radius;							//調べる半径
	bool has_member;								//メンバーの存在
	int within_radius_member_count;					//半径内のメンバーの数
	DirectX::XMFLOAT3 closest_member_position;		//一番近いメンバーの座標
	DirectX::XMFLOAT3 members_center;				//半径内のメンバーの重心
};

