#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <DirectXMath.h>
#include <memory>
#include <cstdint>
#include <string>
#include <unordered_map>

class ShapeRenderer;
class JsonSerializer;
class TransformComponent;
class HateComponent;
class TargetSelectorComponent;

//部隊の感覚器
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

private:
	//敵IDごとの狙う人数を算出
	void CalculateTargetSameCount(uint32_t target_id);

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

	//同じ対象を狙っている数を取得
	int GetTargetSameCount()const;

	//オブジェクトIDの設定
	void SetObjectId(uint32_t id);

	//部隊IDの設定
	void SetSquadId(uint32_t id);

	//TransformComponentの設定
	void SetMyTransform(std::shared_ptr<TransformComponent> transform);

	//HateComponentの設定
	void SetHateComponent(std::shared_ptr<HateComponent> hate);

	//TargetSelectorComponentの設定s
	void SetTargetSelectorComponent(std::shared_ptr<TargetSelectorComponent> target_selector);

private:
	std::weak_ptr<TransformComponent> my_transform_component;			//自身の行列
	std::weak_ptr<HateComponent> hate_component;						//ヘイト部品
	std::weak_ptr<TargetSelectorComponent> target_selector_component;	//対象選択部品

private:
	uint32_t object_id;								//オブジェクトID
	uint32_t squad_id;								//部隊ID
	float counting_radius;							//調べる半径
	bool has_member;								//メンバーの存在
	int within_radius_member_count;					//半径内のメンバーの数
	DirectX::XMFLOAT3 closest_member_position;		//一番近いメンバーの座標
	DirectX::XMFLOAT3 members_center;				//半径内のメンバーの重心

private:
	int target_same_count;							//同じ対象を狙っている数
	std::unordered_map<uint32_t, int> target_list;	//対象のリスト
};

