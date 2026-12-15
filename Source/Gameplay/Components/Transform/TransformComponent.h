#pragma once

#include "Gameplay\Components\Base\Component.h"

#include <DirectXMath.h>

class JsonSerializer;
class GuiInspector;

class TransformComponent : public Component
{
public:
	//コンストラクタ
	TransformComponent();

	//仮想デストラクタ
	virtual ~TransformComponent();

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//ImGuiデバッグ描画処理
	void RenderGui()override;

	//JSON保存用変数登録
	void SetupSerialization(JsonSerializer* serializer)override;

	//GuiInspector専用のインスペクター項目登録
	void SetupInspector(GuiInspector* inspector)override;

public:
	//座標の取得
	const DirectX::XMFLOAT3& GetPosition()const { return position; }

	//座標の設定
	void SetPosition(const DirectX::XMFLOAT3& pos);

	//オイラー角の取得
	const DirectX::XMFLOAT3 GetRotation()const { return rotation; }

	//オイラー角の設定
	void SetRotation(const DirectX::XMFLOAT3& rot);

	//クォータニオンの取得
	const DirectX::XMFLOAT4& GetQuaternion()const { return quaternion; }

	//クォータニオンの設定
	void SetRotationQuaternion(const DirectX::XMFLOAT4& rot);

	//スケールの取得
	const DirectX::XMFLOAT3 GetScale()const { return scale; }

	//スケールの設定
	void SetScale(const DirectX::XMFLOAT3& scl);

	//ワールド座標の取得
	const DirectX::XMMATRIX& GetWorldMatrix()const { return world_matrix; }

	//正面方向を取得
	const DirectX::XMFLOAT3 GetForward()const;

private:
	//行列とクォータニオンの計算処理
	void UpdateWorldMatrix();

	//クォータニオンからオイラー角を算出して同期
	void UpdateEulerFromQuaternion();

	//値変更同期
	void SyncInspectorChanges();

private:
	DirectX::XMFLOAT3 position;		//位置座標
	DirectX::XMFLOAT3 rotation;		//オイラー角
	DirectX::XMFLOAT4 quaternion;	//クォータニオン
	DirectX::XMFLOAT3 scale;		//拡大率
	DirectX::XMFLOAT3 prev_position;//前回の位置座標
	DirectX::XMFLOAT3 prev_rotation;//前回のオイラー角
	DirectX::XMFLOAT3 prev_scale;	//前回の拡大率
	DirectX::XMMATRIX world_matrix;	//ワールド座標
	DirectX::XMFLOAT3 forward_direction;	//正面方向
	bool is_dirty;					//行列計算フラグ
};

