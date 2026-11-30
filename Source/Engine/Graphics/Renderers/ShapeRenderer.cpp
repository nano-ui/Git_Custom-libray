#include "ShapeRenderer.h"
#include "Engine/Graphics/Shaders/CustomShader.h"
#include "Engine\Core\Log\Log.h"
#include "Graphics.h"

#include <cmath>
#include <Engine\Core\MacroTracy.h>

//コンストラクタ
ShapeRenderer::ShapeRenderer(ID3D11Device* device)
{
	//シェーダーの初期化
	custom_shader = std::make_unique<CustomShader>();
	bool success = custom_shader->Initialize("shape_renderer_vs.cso", "shape_renderer_ps.cso");
	_ASSERT_EXPR(success, L"Failed to initialize CustomShader in ShapeRenderer.");

	//定数バッファの作成
	D3D11_BUFFER_DESC buffer_desc = {};
	buffer_desc.ByteWidth = sizeof(constant_buffer_data);
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.GetAddressOf());

	//各基本メッシュを生成
	CreateBoxMesh(device);
	CreateSphereMesh(device, SUBDIVISIONS);
	CreateCylinderMesh(device, SUBDIVISIONS);
	CreateRingMesh(device, SUBDIVISIONS);
}

//デストラクタ
ShapeRenderer::~ShapeRenderer()
{
	instances.clear();
	if (custom_shader)
	{
		custom_shader.reset();
	}
	constant_buffer.Reset();
	box_mesh.vertex_buffer.Reset();
	sphere_mesh.vertex_buffer.Reset();
	cylinder_mesh.vertex_buffer.Reset();
	ring_mesh.vertex_buffer.Reset();
}

//箱の描画登録
void ShapeRenderer::DrawBox(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT4& rotation, const DirectX::XMFLOAT3& size, const DirectX::XMFLOAT4& color, ShapeDrawMode mode)
{
	//行列合成
	DirectX::XMMATRIX scale_matrix = DirectX::XMMatrixScaling(size.x, size.y, size.z);
	DirectX::XMMATRIX rotation_matrix = DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&rotation));
	DirectX::XMMATRIX translation_matrix = DirectX::XMMatrixTranslation(position.x, position.y, position.z);
	DirectX::XMMATRIX world = scale_matrix * rotation_matrix * translation_matrix;

	//描画リストに登録
	instance new_instance = {};
	new_instance.target_mesh = &box_mesh;
	DirectX::XMStoreFloat4x4(&new_instance.world_matrix, world);
	new_instance.color = color;
	new_instance.mode = mode;
	instances.push_back(new_instance);
}

//球の描画登録
void ShapeRenderer::DrawSphere(const DirectX::XMFLOAT3& position, float radius, const DirectX::XMFLOAT4& color, ShapeDrawMode mode)
{
	//行列合成
	DirectX::XMMATRIX world = DirectX::XMMatrixScaling(radius, radius, radius) * DirectX::XMMatrixTranslation(position.x, position.y, position.z);

	//描画リストに登録
	instance new_instance = {};
	new_instance.target_mesh = &sphere_mesh;
	DirectX::XMStoreFloat4x4(&new_instance.world_matrix, world);
	new_instance.color = color;
	new_instance.mode = mode;
	instances.push_back(new_instance);
}

//円柱の描画登録
void ShapeRenderer::DrawCylinder(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT4& rotation, float radius, float height, const DirectX::XMFLOAT4& color, ShapeDrawMode mode)
{
	//行列合成
	DirectX::XMMATRIX scale_matrix = DirectX::XMMatrixScaling(radius, height, radius);
	DirectX::XMMATRIX rotation_matrix = DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&rotation));
	DirectX::XMMATRIX translation_matrix = DirectX::XMMatrixTranslation(position.x, position.y, position.z);
	DirectX::XMMATRIX world = scale_matrix * rotation_matrix * translation_matrix;

	//描画リストに登録
	instance new_instance = {};
	new_instance.target_mesh = &cylinder_mesh;
	DirectX::XMStoreFloat4x4(&new_instance.world_matrix, world);
	new_instance.color = color;
	new_instance.mode = mode;
	instances.push_back(new_instance);
}

//カプセルの描画登録
void ShapeRenderer::DrawCapsule(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT4& rotation, float radius, float height, const DirectX::XMFLOAT4& color, ShapeDrawMode mode)
{
	//中心の円柱作成
	float cylinder_height = height - (radius * 2.0f);
	if (cylinder_height < 0.0f)cylinder_height = 0.0f;
	DrawCylinder(position, rotation, radius, cylinder_height, color, mode);

	//クォータニオンから回転行列を生成
	DirectX::XMMATRIX rotation_matrix = DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&rotation));

	//上下の球のローカルオフセットを計算
	DirectX::XMVECTOR offset_vec = DirectX::XMVectorSet(0.0f, cylinder_height * 0.5f, 0.0f, 0.0f);

	//回転行列を掛けてワールド空間でのオフセット方向ベクトルを算出
	DirectX::XMVECTOR top_offset = DirectX::XMVector3TransformNormal(offset_vec, rotation_matrix);
	DirectX::XMVECTOR bottom_offset = DirectX::XMVector3TransformNormal(DirectX::XMVectorNegate(offset_vec), rotation_matrix);

	DirectX::XMVECTOR pos_vec = DirectX::XMLoadFloat3(&position);
	DirectX::XMFLOAT3 top_pos, bottom_pos;
	DirectX::XMStoreFloat3(&top_pos, DirectX::XMVectorAdd(pos_vec, top_offset));
	DirectX::XMStoreFloat3(&bottom_pos, DirectX::XMVectorAdd(pos_vec, bottom_offset));

	//算出した座標で上下の球を登録
	DrawSphere(top_pos, radius, color, mode);
	DrawSphere(bottom_pos, radius, color, mode);
}

//扇形の描画登録
void ShapeRenderer::DrawFan(
	const DirectX::XMFLOAT3& center,
	float rotation_y, 
	float radius, 
	float angle,
	const DirectX::XMFLOAT4 color,
	ShapeDrawMode mode)
{
	if (radius <= 0.0f || angle <= 0.0f)
	{
		LOG_WARNING({ u8"デバッグ",u8"描画" }, u8"無効な半径または角度が指定されました。\n");
		return;
	}

	//扇形の「左端の角度」と「右端の角度」を算出
	float right_angle = rotation_y + (angle * 0.5f);
	float left_angle = rotation_y - (angle * 0.5f);

	//角度から先端座標への変換
	DirectX::XMFLOAT3 right_pos;
	right_pos.x = center.x + (radius * sinf(right_angle));
	right_pos.y = center.y;
	right_pos.z = center.z + (radius * cosf(right_angle));

	DirectX::XMFLOAT3 left_pos;
	left_pos.x = center.x + (radius * sinf(left_angle));
	left_pos.y = center.y;
	left_pos.z = center.z + (radius * cosf(left_angle));

	//2点間を結ぶ円柱パラメータの計算

	//左の円柱を描画
	DirectX::XMFLOAT3 mid_pos_left = {
		(center.x + left_pos.x) * 0.5f,
		(center.y + left_pos.y) * 0.5f,
		(center.z + left_pos.z) * 0.5f
	};

	float height = radius;
	DirectX::XMVECTOR v_quaternion = DirectX::XMQuaternionRotationRollPitchYaw(DirectX::XM_PIDIV2, left_angle, 0.0f);
	DirectX::XMFLOAT4 quaternion = {};
	DirectX::XMStoreFloat4(&quaternion, v_quaternion);
	static constexpr float LINE_RADIUS = 0.02f;
	DrawCylinder(mid_pos_left, quaternion, LINE_RADIUS, height, color, mode);

	//右の円柱を描画
	DirectX::XMFLOAT3 mid_pos_right = {
		(center.x + right_pos.x) * 0.5f,
		(center.y + right_pos.y) * 0.5f,
		(center.z + right_pos.z) * 0.5f
	};
	v_quaternion = DirectX::XMQuaternionRotationRollPitchYaw(DirectX::XM_PIDIV2, right_angle, 0.0f);
	DirectX::XMStoreFloat4(&quaternion, v_quaternion);
	DrawCylinder(mid_pos_right, quaternion, LINE_RADIUS, height, color, mode);

	//円弧（外周の曲線）の描画
	static constexpr int SUBDIVISIONS = 16;
	float step_angle = angle / static_cast<float>(SUBDIVISIONS);

	for (int i = 0; i < SUBDIVISIONS; ++i)
	{
		float current_angle = left_angle + step_angle * i;
		float next_angle = left_angle + step_angle * (i + 1);

		DirectX::XMFLOAT3 p1 = {
			center.x + (radius * sinf(current_angle)),
			center.y,
			center.z + (radius * cosf(current_angle)),
		};

		DirectX::XMFLOAT3 p2 = {
			center.x + (radius * sinf(next_angle)),
			center.y,
			center.z + (radius * cosf(next_angle)),
		};

		DirectX::XMFLOAT3 arc_mid_pos = {
			(p1.x + p2.x) * 0.5f,
			(p1.y + p2.y) * 0.5f,
			(p1.z + p2.z) * 0.5f
		};

		float arc_height = 0.0f;
		DirectX::XMVECTOR v_p1 = DirectX::XMLoadFloat3(&p1);
		DirectX::XMVECTOR v_p2 = DirectX::XMLoadFloat3(&p2);
		DirectX::XMVECTOR v = DirectX::XMVectorSubtract(v_p2, v_p1);
		v = DirectX::XMVector3Length(v);
		arc_height = DirectX::XMVectorGetX(v);

		float arc_yaw = atan2f((p2.x - p1.x), (p2.z - p1.z));
		v_quaternion = DirectX::XMQuaternionRotationRollPitchYaw(DirectX::XM_PIDIV2, arc_yaw, 0.0f);
		DirectX::XMStoreFloat4(&quaternion, v_quaternion);
		DrawCylinder(arc_mid_pos, quaternion, LINE_RADIUS, arc_height, color, mode);
	}
}

//ドーナツ型の描画登録
void ShapeRenderer::DrawRing(
	const DirectX::XMFLOAT3& center, 
	float inner_radius,
	float outer_radius,
	const DirectX::XMFLOAT4& rotation,
	const DirectX::XMFLOAT4& color,
	ShapeDrawMode mode)
{
	if (inner_radius <= 0.0f || outer_radius <= 0.0f)return;
	if (inner_radius >= outer_radius)return;

	//拡大縮小（スケール）行列を作成
	DirectX::XMMATRIX matrix_scale = DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);

	//回転行列と移動行列を作成
	DirectX::XMVECTOR v_rotation = DirectX::XMLoadFloat4(&rotation);
	DirectX::XMMATRIX matrix_rotation = DirectX::XMMatrixRotationQuaternion(v_rotation);
	DirectX::XMMATRIX matrix_translation = DirectX::XMMatrixTranslation(center.x, center.y, center.z);

	//ワールド行列を合成
	DirectX::XMMATRIX matrix_world = matrix_scale * matrix_rotation * matrix_translation;

	//描画リストに登録
	instance new_instance = {};
	new_instance.target_mesh = &ring_mesh;
	DirectX::XMStoreFloat4x4(&new_instance.world_matrix, matrix_world);
	new_instance.color = color;
	new_instance.mode = mode;
	new_instance.inner_radius = inner_radius;
	new_instance.outer_radius = outer_radius;
	instances.push_back(new_instance);
}

//グリッド線を描画登録
void ShapeRenderer::DrawGrid(const DirectX::XMFLOAT3& center, float size, int divisions, const DirectX::XMFLOAT4& color)
{
	if (divisions <= 0)return;

	//線の太さ
	static constexpr float line_thickness = 0.01f;
	const float half_size = size * 0.5f;
	const float step = size / static_cast<float>(divisions);

	const DirectX::XMFLOAT4 identity_rotation = { 0.0f,0.0f,0.0f,1.0f };

	for (int i = 0; i <= divisions; i++)
	{
		//Z方向（奥行き方向）のグリッド線
		const float offset = -half_size + (static_cast<float>(i) * step);
		DirectX::XMFLOAT3 pos_z = { center.x + offset,center.y,center.z };
		DirectX::XMFLOAT3 size_z = { line_thickness, line_thickness, size };
		DrawBox(pos_z, identity_rotation, size_z, color, ShapeDrawMode::Wireframe);

		//X方向（横方向）のグリッド線
		DirectX::XMFLOAT3 pos_x = { center.x, center.y, center.z + offset };
		DirectX::XMFLOAT3 size_x = { size, line_thickness, line_thickness };
		DrawBox(pos_x, identity_rotation, size_x, color, ShapeDrawMode::Wireframe);
	}
}

//蓄積された全図形の描画実行とリストクリア
void ShapeRenderer::Render(ID3D11DeviceContext* context, const DirectX::XMFLOAT4X4& view, const DirectX::XMFLOAT4X4& projection)
{
	BS_PROFILE_FUNCTION();

	if (instances.empty())return;

	//パイプライン設定
	custom_shader->Apply();
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	auto states = Graphics::Instance().GetPipelineStates();

	DirectX::XMMATRIX view_matrix = DirectX::XMLoadFloat4x4(&view);
	DirectX::XMMATRIX proj_matrix = DirectX::XMLoadFloat4x4(&projection);
	DirectX::XMMATRIX vp_matrix = view_matrix * proj_matrix;

	//登録したインスタンスを全てループ
	for (const instance& inst : instances)
	{
		if (!inst.target_mesh->vertex_buffer)continue;
		if (inst.target_mesh == &ring_mesh)
		{
			std::vector<DirectX::XMFLOAT3> vertices = UpdateRingMesh(SUBDIVISIONS, inst.outer_radius, inst.inner_radius);
			D3D11_MAPPED_SUBRESOURCE mapped = {};
			if (!SUCCEEDED(context->Map(ring_mesh.vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
			{
				LOG_ERROR({ u8"設定" }, u8"バッファ容量が指定値を超えています");
				continue;
			}
			memcpy(mapped.pData, vertices.data(), sizeof(DirectX::XMFLOAT3) * vertices.size());
			context->Unmap(ring_mesh.vertex_buffer.Get(), 0);
		}

		UINT stride = sizeof(DirectX::XMFLOAT3);
		UINT offset = 0;
		context->IASetVertexBuffers(0, 1, inst.target_mesh->vertex_buffer.GetAddressOf(), &stride, &offset);
		DirectX::XMMATRIX world_matrix = DirectX::XMLoadFloat4x4(&inst.world_matrix);
		constant_buffer_data cb_data = {};
		DirectX::XMStoreFloat4x4(&cb_data.world_view_projection, world_matrix * vp_matrix);

		//メッシュの生成
		if (inst.mode == ShapeDrawMode::Solid || inst.mode == ShapeDrawMode::SolidAndWireframe)
		{
			context->RSSetState(states->GetRasterizerState(0).Get());
			cb_data.color = inst.color;
			if (inst.mode == ShapeDrawMode::SolidAndWireframe)cb_data.color.w *= 0.5f;
			context->UpdateSubresource(constant_buffer.Get(), 0, nullptr, &cb_data, 0, 0);
			context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());
			context->PSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());
			context->Draw(inst.target_mesh->vertex_count, 0);
		}

		//枠線の描画
		if (inst.mode == ShapeDrawMode::Wireframe || inst.mode == ShapeDrawMode::SolidAndWireframe)
		{
			context->RSSetState(states->GetRasterizerState(1).Get());
			cb_data.color = inst.color;
			if (inst.mode == ShapeDrawMode::SolidAndWireframe) cb_data.color = { 0.0f,0.0f,0.0f,1.0f };
			context->UpdateSubresource(constant_buffer.Get(), 0, nullptr, &cb_data, 0, 0);
			context->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());
			context->PSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());
			context->Draw(inst.target_mesh->vertex_count, 0);
		}
	}
	instances.clear();
}

//メッシュ生成の共通関数
void ShapeRenderer::CreateMesh(ID3D11Device* device, const std::vector<DirectX::XMFLOAT3>& vertices, mesh& out_mesh)
{
	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = static_cast<UINT>(sizeof(DirectX::XMFLOAT3) * vertices.size());
	buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	D3D11_SUBRESOURCE_DATA init_data{};
	init_data.pSysMem = vertices.data();
	device->CreateBuffer(&buffer_desc, &init_data, out_mesh.vertex_buffer.GetAddressOf());
	out_mesh.vertex_count = static_cast<UINT>(vertices.size());
}

//箱メッシュ生成
void ShapeRenderer::CreateBoxMesh(ID3D11Device* device)
{
	std::vector<DirectX::XMFLOAT3> vertecies;

	//8つの頂点
	DirectX::XMFLOAT3 p[8] = {
		{-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
		{-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}
	};

	//6つの面をそれぞれ2つの三角形で構成
	int indices[] = {
		0,1,2,0,2,3,	//正面
		1,5,6,1,6,2,	//右側
		5,4,7,5,7,6,	//背面
		4,0,3,4,3,7,	//左面
		3,2,6,3,6,7,	//上面
		4,5,1,4,1,0		//下面
	};
	for (int i = 0; i < 36; i++)vertecies.push_back(p[indices[i]]);
	CreateMesh(device, vertecies, box_mesh);
}

//球メッシュ生成
void ShapeRenderer::CreateSphereMesh(ID3D11Device* device, int subdivisions)
{
	std::vector<DirectX::XMFLOAT3> vertices;
	int slices = subdivisions;
	int stacks = subdivisions / 2;

	//緯度と経度に基づいて球体を三角形で分割生成
	for (int i = 0; i < stacks; i++)
	{
		float phi1 = DirectX::XM_PI * i / stacks - DirectX::XM_PIDIV2;
		float phi2 = DirectX::XM_PI * (i + 1) / stacks - DirectX::XM_PIDIV2;
		float y1 = std::sinf(phi1);
		float r1 = std::cosf(phi1);
		float y2 = std::sinf(phi2);
		float r2 = std::cosf(phi2);
		for (int j = 0; j < slices; j++)
		{
			float theta1 = DirectX::XM_2PI * j / slices;
			float theta2 = DirectX::XM_2PI * (j + 1) / slices;

			DirectX::XMFLOAT3 p1 = { r1 * std::cosf(theta1),y1,r1 * std::sinf(theta1) };
			DirectX::XMFLOAT3 p2 = { r1 * std::cosf(theta2),y1,r1 * std::sinf(theta2) };
			DirectX::XMFLOAT3 p3 = { r2 * std::cosf(theta1),y2,r2 * std::sinf(theta1) };
			DirectX::XMFLOAT3 p4 = { r2 * std::cosf(theta2),y2,r2 * std::sinf(theta2) };

			//1マスの四角形を2つの三角形に分割して登録
			vertices.push_back(p1); vertices.push_back(p3); vertices.push_back(p2);
			vertices.push_back(p2); vertices.push_back(p3); vertices.push_back(p4);
		}
	}
	CreateMesh(device, vertices, sphere_mesh);
}

//円柱メッシュ生成
void ShapeRenderer::CreateCylinderMesh(ID3D11Device* device, int subdivisions)
{
	std::vector<DirectX::XMFLOAT3> vertices;
	float step = DirectX::XM_2PI / subdivisions;
	DirectX::XMFLOAT3 top_center = { 0.0f,0.5f,0.0f };
	DirectX::XMFLOAT3 bottom_center = { 0.0f,-0.5f,0.0f };

	//上下面と側面を三角形で分割生成
	for (int i = 0; i < subdivisions; i++)
	{
		float a1 = i * step;
		float a2 = ((i + 1) % subdivisions) * step;

		DirectX::XMFLOAT3 t1 = { std::cosf(a1),0.5f,std::sinf(a1) };
		DirectX::XMFLOAT3 t2 = { std::cosf(a2),0.5f,std::sinf(a2) };
		DirectX::XMFLOAT3 b1 = { std::cosf(a1),-0.5f,std::sinf(a1) };
		DirectX::XMFLOAT3 b2 = { std::cosf(a2),-0.5f,std::sinf(a2) };

		//上面
		vertices.push_back(top_center); vertices.push_back(t1); vertices.push_back(t2);
		//下面
		vertices.push_back(bottom_center); vertices.push_back(b2); vertices.push_back(b1);
		//側面
		vertices.push_back(t1); vertices.push_back(b1); vertices.push_back(b2);
		vertices.push_back(t1); vertices.push_back(b2); vertices.push_back(t2);
	}
	CreateMesh(device, vertices, cylinder_mesh);
}

//ドーナツ型メッシュ生成
void ShapeRenderer::CreateRingMesh(ID3D11Device* device, int subdivisions)
{
	//ガード処理
	if (subdivisions < 3)return;
	static constexpr float outer_diameter = 1.0f;
	static constexpr float inner_diameter = 0.8f;
	std::vector<DirectX::XMFLOAT3> vertices = UpdateRingMesh(subdivisions, outer_diameter, inner_diameter);

	//頂点バッファを生成
	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = static_cast<UINT>(sizeof(DirectX::XMFLOAT3) * vertices.size());
	buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
	buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	D3D11_SUBRESOURCE_DATA init_data{};
	init_data.pSysMem = vertices.data();
	device->CreateBuffer(&buffer_desc, &init_data, ring_mesh.vertex_buffer.GetAddressOf());
	ring_mesh.vertex_count = static_cast<UINT>(vertices.size());

	//CreateMesh(device, vertices, ring_mesh);
}

//リングメッシュの更新
std::vector<DirectX::XMFLOAT3> ShapeRenderer::UpdateRingMesh(int subdivisions, float outer_diameter, float inner_diameter)
{
	//定数と頂点リストの準備
	float step = DirectX::XM_2PI / subdivisions;
	std::vector<DirectX::XMFLOAT3> vertices;
	float current_angle = 0.0f;
	float next_angle = 0.0f;

	//ループで各分割の4頂点を計算
	for (int i = 0; i < subdivisions; ++i)
	{
		current_angle = i * step;
		next_angle = (i + 1) * step;
		DirectX::XMFLOAT3 out1 = { 0.0f,0.0f,0.0f };
		out1.x = outer_diameter * cosf(current_angle);
		out1.z = outer_diameter * sinf(current_angle);
		DirectX::XMFLOAT3 out2 = { 0.0f,0.0f,0.0f };
		out2.x = outer_diameter * cosf(next_angle);
		out2.z = outer_diameter * sinf(next_angle);
		DirectX::XMFLOAT3 in1 = { 0.0f,0.0f,0.0f };
		in1.x = inner_diameter * cosf(current_angle);
		in1.z = inner_diameter * sinf(current_angle);
		DirectX::XMFLOAT3 in2 = { 0.0f,0.0f,0.0f };
		in2.x = inner_diameter * cosf(next_angle);
		in2.z = inner_diameter * sinf(next_angle);

		//2つの三角形として頂点を登録
		vertices.push_back(out1);
		vertices.push_back(in1);
		vertices.push_back(in2);
		vertices.push_back(in2);
		vertices.push_back(out2);
		vertices.push_back(out1);
	}
	return vertices;
}

