#include "TransformComponent.h"
#include "Editor\Inspector\GuiInspector.h"
#include "Serialization\JsonSerializer.h"

#include <imgui.h>
#include <Windows.h>
#include <cmath>

//コンストラクタ
TransformComponent::TransformComponent()
	:position({ 0.0f,0.0f,0.0f })
	, rotation({ 0.0f,0.0f,0.0f })
	, quaternion({ 0.0f,0.0f,0.0f,1.0f })
	, scale({ 1.0f,1.0f,1.0f })
	, world_matrix(DirectX::XMMatrixIdentity())
	, is_dirty(true)
{
	SetComponentName(u8"トランスフォーム");
}

//仮想デストラクタ
TransformComponent::~TransformComponent()
{
}

//初期化処理
void TransformComponent::Initialize()
{
	Component::Initialize();

	position = { 0.0f,0.0f,0.0f };
	rotation = { 0.0f,0.0f,0.0f };
	quaternion = { 0.0f,0.0f,0.0f,1.0f };
	scale = { 1.0f,1.0f,1.0f };
	prev_position = position;
	prev_rotation = rotation;
	prev_scale = scale;
	world_matrix = DirectX::XMMatrixIdentity();
	is_dirty = true;

	UpdateWorldMatrix();
}

//更新処理
void TransformComponent::Update(float elapsed_time)
{
	if (!is_active)return;
	SyncInspectorChanges();
	if (is_dirty)UpdateWorldMatrix();
}

//ImGuiデバッグ描画処理
void TransformComponent::RenderGui()
{
	if (!is_active)return;
}

//JSON保存用変数登録
void TransformComponent::SetupSerialization(JsonSerializer* serializer)
{
	serializer->RegisterVariable<DirectX::XMFLOAT3>(u8"座標", &position, SerializeTarget::Base);
	serializer->RegisterVariable<DirectX::XMFLOAT3>(u8"回転", &rotation, SerializeTarget::Base);
	serializer->RegisterVariable<DirectX::XMFLOAT3>(u8"拡大", &scale, SerializeTarget::Base);
}

//GuiInspector専用のインスペクター項目登録
void TransformComponent::SetupInspector(GuiInspector* inspector)
{
	inspector->RegisterVariable(u8"座標", &position, GetComponentName());
	inspector->RegisterVariable(u8"回転", &rotation, GetComponentName());
	inspector->RegisterVariable(u8"拡大", &scale, GetComponentName());
}

//座標の設定
void TransformComponent::SetPosition(const DirectX::XMFLOAT3& pos)
{
	if (!is_active)return;
	position = pos;
	is_dirty = true;
}

//オイラー角の設定
void TransformComponent::SetRotation(const DirectX::XMFLOAT3& rot)
{
	if (std::isnan(rot.x) || std::isnan(rot.y) || std::isnan(rot.z))
	{
		OutputDebugStringA("[TransformComponent エラー] SetRotation: オイラー角に NaN が検出されたため処理をスキップしました。\n");
		return;
	}

	rotation = rot;

	DirectX::XMVECTOR quaternion_vec = DirectX::XMQuaternionRotationRollPitchYaw(
		rotation.x,
		rotation.y,
		rotation.z
	);
	DirectX::XMStoreFloat4(&quaternion, quaternion_vec);

	is_dirty = true;
}

//クォータニオンの設定
void TransformComponent::SetRotationQuaternion(const DirectX::XMFLOAT4& rot)
{
	if (std::isnan(rot.x) || std::isnan(rot.y) || std::isnan(rot.z) || std::isnan(rot.w))
	{
		OutputDebugStringA("[TransformComponent エラー] SetRotationQuaternion: クォータニオンに NaN が検出されたため処理をスキップしました。\n");
		return;
	}

	quaternion = rot;
	UpdateEulerFromQuaternion();
	is_dirty = true;
}

//スケールの設定
void TransformComponent::SetScale(const DirectX::XMFLOAT3& scl)
{
	scale = scl;
	is_dirty = true;
}

//正面ベクトルを取得
const DirectX::XMFLOAT3 TransformComponent::GetForward() const
{
	return forward_direction;
}

//行列とクォータニオンの計算処理
void TransformComponent::UpdateWorldMatrix()
{
	//オイラー角からクォータニオンへの変換
	DirectX::XMVECTOR quaternion_vec = DirectX::XMLoadFloat4(&quaternion);

	//各変換行列の作成
	DirectX::XMMATRIX matrix_scale = DirectX::XMMatrixScaling(scale.x, scale.y, scale.z);
	DirectX::XMMATRIX matrix_rotation = DirectX::XMMatrixRotationQuaternion(quaternion_vec);
	DirectX::XMMATRIX matrix_translation = DirectX::XMMatrixTranslation(position.x, position.y, position.z);

	//ワールド行列の合成
	world_matrix = matrix_scale * matrix_rotation * matrix_translation;

	//正面方向を算出
	DirectX::XMVECTOR v_front_rotation = matrix_rotation.r[2];
	DirectX::XMStoreFloat3(&forward_direction, v_front_rotation);

	//計算完了したためフラグ解除
	is_dirty = false;
}

//クォータニオンからオイラー角を算出して同期
void TransformComponent::UpdateEulerFromQuaternion()
{
	DirectX::XMVECTOR quat_vec = DirectX::XMLoadFloat4(&quaternion);
	DirectX::XMMATRIX rot_matrix = DirectX::XMMatrixRotationQuaternion(quat_vec);
	DirectX::XMFLOAT4X4 m = {};
	DirectX::XMStoreFloat4x4(&m, rot_matrix);

	constexpr float gimbal_threshold = 0.99999f;
	constexpr float half_pi = 1.57079632679f;

	float sin_pitch = -m._32;

	if (sin_pitch > gimbal_threshold)
	{
		rotation.x = half_pi;
		rotation.y = std::atan2(-m._21, m._11);
		rotation.z = 0.0f;
	}
	else if (sin_pitch < -gimbal_threshold)
	{
		rotation.x = -half_pi;
		rotation.y = std::atan2(-m._21, m._11);
		rotation.z = 0.0f;
	}
	else
	{
		rotation.x = std::asin(sin_pitch);
		rotation.y = std::atan2(m._31, m._33);
		rotation.z = std::atan2(m._12, m._22);
	}
}

//値変更同期
void TransformComponent::SyncInspectorChanges()
{
	if (rotation.x != prev_rotation.x || rotation.y != prev_rotation.y || rotation.z != prev_rotation.z)
	{
		SetRotation(rotation);
		prev_rotation = rotation;
	}

	if (position.x != prev_position.x || position.y != prev_position.y || position.z != prev_position.z)
	{
		prev_position = position;
		is_dirty = true;
	}

	if (scale.x != prev_scale.x || scale.y != prev_scale.y || scale.z != prev_scale.z)
	{
		prev_scale = scale;
		is_dirty = true;
	}
}
