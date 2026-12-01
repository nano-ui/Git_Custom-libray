#include "sprite_batch.h"
#include "Engine/Core/misc.h"
#include <sstream>
#include <WICTextureLoader.h>
#include <filesystem>

//頂点情報のセット{位置情報,色}
//vertex vertices[]
//{
//	{{-1.0f,+1.0f,0},	{1,1,1,1},{0,0}},
//	{{+1.0f,-1.0f,0},	{1,1,1,1},{1,0}},
//	{{-1.0f,+1.0f,0},	{1,1,1,1},{0,1}},
//	{{+1.0f,-1.0f,0},	{1,1,1,1},{1,1}},
//};


sprite_batch::sprite_batch(
	ID3D11Device* device,
	const wchar_t* filename,
	size_t max_sprites) :max_vertices(max_sprites * 6)
{
	HRESULT hr{ S_OK };

	//頂点バッファオブジェクトの生成
	D3D11_BUFFER_DESC buffer_desc{};
	buffer_desc.ByteWidth = static_cast<UINT>(sizeof(vertex) * max_vertices);
	buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
	buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	buffer_desc.MiscFlags = 0;
	buffer_desc.StructureByteStride = 0;
	hr = device->CreateBuffer(
		&buffer_desc,
		NULL,
		&vertex_buffer);

	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));



	// 頂点シェーダオブジェクトの生成
	const char* cso_name{ "sprite_vs.cso" };
	std::filesystem::path fpath("Shaders/Compiled");
	fpath /= cso_name;

	FILE* fp{};
	fopen_s(&fp, fpath.string().c_str(), "rb");
	_ASSERT_EXPR_A(fp, "CSO File not found");

	fseek(fp, 0, SEEK_END);
	long cso_sz{ ftell(fp) };
	fseek(fp, 0, SEEK_SET);

	std::unique_ptr<unsigned char[]>cso_data{ std::make_unique<unsigned char[]>(cso_sz) };
	fread(cso_data.get(), cso_sz, 1, fp);
	fclose(fp);

	hr = device->CreateVertexShader(cso_data.get(), cso_sz, nullptr, &vertex_shader);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));


	//入力レイアウトオブジェクトの生成
	D3D11_INPUT_ELEMENT_DESC input_element_desc[]
	{
		{"POSITION",0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
		D3D11_APPEND_ALIGNED_ELEMENT,D3D11_INPUT_PER_VERTEX_DATA,0},
		{"COLOR",0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
		D3D11_APPEND_ALIGNED_ELEMENT,D3D11_INPUT_PER_VERTEX_DATA,0},
		{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,
		 D3D11_APPEND_ALIGNED_ELEMENT,D3D11_INPUT_PER_VERTEX_DATA,0},
	};
	hr = device->CreateInputLayout(input_element_desc, _countof(input_element_desc),
		cso_data.get(), cso_sz, &input_layout);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));




	// ピクセルシェーダーの読み込み
	const char* ps_cso_name{ "sprite_ps.cso" };
	std::filesystem::path ps_fpath("Shaders/Compiled");
	ps_fpath /= ps_cso_name;

	// 意図しない挙動やパスミスを防ぐための日本語デバッグ出力
	OutputDebugStringA(("Loading Pixel Shader from: " + ps_fpath.string() + "\n").c_str());

	// ステップ2: 既存の変数 fp を再利用してバイナリ読み込みモードでファイルを開く
	fp = nullptr;
	fopen_s(&fp, ps_fpath.string().c_str(), "rb");
	_ASSERT_EXPR_A(fp, "CSO File not found");

	// ステップ3: 既存の変数 cso_sz にファイルサイズを再代入する
	fseek(fp, 0, SEEK_END);
	cso_sz = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	// ステップ4: 既存のスマートポインタ cso_data に新しいメモリ領域を割り当て直す
	cso_data = std::make_unique<unsigned char[]>(cso_sz);
	fread(cso_data.get(), cso_sz, 1, fp);
	fclose(fp);

	// ステップ5: 読み込んだバイナリデータからピクセルシェーダーオブジェクトを生成する
	hr = device->CreatePixelShader(cso_data.get(), cso_sz, nullptr, &pixel_shader);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	//テクスチャの読み込み
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	hr = DirectX::CreateWICTextureFromFileEx(
		device,
		filename,
		0,
		D3D11_USAGE_DEFAULT,
		D3D11_BIND_SHADER_RESOURCE,
		0,
		0,
		DirectX::WIC_LOADER_FORCE_SRGB,
		resource.GetAddressOf(),
		shader_resource_view.GetAddressOf()
	);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2d;
	hr = resource.As(&texture2d);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	texture2d->GetDesc(&texture2d_desc);

	logical_size = { 0.0f,0.0f };
	is_active = false;
}

sprite_batch::~sprite_batch()
{
}


void sprite_batch::render(ID3D11DeviceContext* immediate_context,
	float dx, float dy,		//矩形の左上の座標（スクリーン座標系）  
	float dw, float dh,		//矩形のサイズ（スクリーン座標系）
	float r, float g, float b, float a,
	float angle,
	float sx, float sy, float sw, float sh)
{

	//スクリーン(ビューポート)のサイズを取得
	D3D11_VIEWPORT viewport{};
	UINT num_viewport{ 1 };
	immediate_context->RSGetViewports(&num_viewport, &viewport);


	if (is_active && logical_size.x > 0.0f && logical_size.y > 0.0f)
	{
		//比率の統一
		float scale_x = viewport.Width / logical_size.x;
		float scale_y = viewport.Height / logical_size.y;
		float scale = (std::min)(scale_x, scale_y);
		//中央寄せ
		DirectX::XMFLOAT2 offset = { 0.0f,0.0f };
		offset.x = (viewport.Width - logical_size.x * scale) * 0.5f;
		offset.y = (viewport.Height - logical_size.y * scale) * 0.5f;
		//共通化
		dw *= scale;
		dh *= scale;
		dx = offset.x + dx * scale;
		dy = offset.y + dy * scale;
	}

	//短形の各頂点座標を計算
	//		(x0, y0)*----* (x1, y1)  
	//				|   /|
	//				|  / |
	//				| /  |
	//				|/   |
	//		(x2, y2)*----* (x3, y3) 

	//left-top
	float x0{ dx };
	float y0{ dy };
	//right-top
	float x1{ dx + dw };
	float y1{ dy };
	//left-bottom
	float x2{ dx };
	float y2{ dy + dh };
	//right-bottom
	float x3{ dx + dw };
	float y3{ dy + dh };

	auto rotate = [](float& x, float& y, float cx, float cy, float angle)
		{
			//描画の中心を原点に移動
			x -= cx;
			y -= cy;

			//sin,cosの角度を求めてる
			float cos{ cosf(DirectX::XMConvertToRadians(angle)) };
			float sin{ sinf(DirectX::XMConvertToRadians(angle)) };

			//平行移動する値を入れている
			float tx{ x }, ty{ y };

			//座標を回転するためのアフィン変換行列を行っている
			x = cos * tx + -sin * ty;
			y = sin * tx + cos * ty;

			//元の描画位置に移動
			x += cx;
			y += cy;
		};
	//回転の中心を短形の中心点にした場合
	float cx = dx + dw * 0.5f;
	float cy = dy + dh * 0.5f;
	rotate(x0, y0, cx, cy, angle);
	rotate(x1, y1, cx, cy, angle);
	rotate(x2, y2, cx, cy, angle);
	rotate(x3, y3, cx, cy, angle);


	//スクリーン座標系からNDCへの変換
	x0 = 2.0f * x0 / viewport.Width - 1.0f;
	y0 = 1.0f - 2.0f * y0 / viewport.Height;
	x1 = 2.0f * x1 / viewport.Width - 1.0f;
	y1 = 1.0f - 2.0f * y1 / viewport.Height;
	x2 = 2.0f * x2 / viewport.Width - 1.0f;
	y2 = 1.0f - 2.0f * y2 / viewport.Height;
	x3 = 2.0f * x3 / viewport.Width - 1.0f;
	y3 = 1.0f - 2.0f * y3 / viewport.Height;

	float U0{ sx / texture2d_desc.Width };
	float V0{ sy / texture2d_desc.Height };
	float U1{ (sx + sw) / texture2d_desc.Width };
	float V1{ (sy + sh) / texture2d_desc.Height };

	vertices.push_back({ {x0,y0,0},{r,g,b,a},{U0,V0} });
	vertices.push_back({ {x1,y1,0},{r,g,b,a},{U1,V0} });
	vertices.push_back({ {x2,y2,0},{r,g,b,a},{U0,V1} });
	vertices.push_back({ {x2,y2,0},{r,g,b,a},{U0,V1} });
	vertices.push_back({ {x1,y1,0},{r,g,b,a},{U1,V0} });
	vertices.push_back({ {x3,y3,0},{r,g,b,a},{U1,V1} });
}

void sprite_batch::render(
	ID3D11DeviceContext* immediate_context,
	float dx, float dy, float dw, float dh,
	float r, float g, float b, float a,
	float angle)
{
	//スクリーン(ビューポート)のサイズを取得
	D3D11_VIEWPORT viewport{};
	UINT num_viewport{ 1 };
	immediate_context->RSGetViewports(&num_viewport, &viewport);

	//短形の各頂点座標を計算
	//		(x0, y0)*----* (x1, y1)  
	//				|   /|
	//				|  / |
	//				| /  |
	//				|/   |
	//		(x2, y2)*----* (x3, y3) 

	//left-top
	float x0{ dx };
	float y0{ dy };
	//right-top
	float x1{ dx + dw };
	float y1{ dy };
	//left-bottom
	float x2{ dx };
	float y2{ dy + dh };
	//right-bottom
	float x3{ dx + dw };
	float y3{ dy + dh };

	auto rotete = [](float& x, float& y, float cx, float cy, float angle)
		{
			//描画の中心を原点に移動
			x -= cx;
			y -= cy;

			//sin,cosの角度を求めてる
			float cos{ cosf(DirectX::XMConvertToRadians(angle)) };
			float sin{ sinf(DirectX::XMConvertToRadians(angle)) };

			//平行移動する値を入れている
			float tx{ x }, ty{ y };

			//座標を回転するためのアフィン変換行列を行っている
			x = cos * tx + -sin * ty;
			y = sin * tx + cos * ty;

			//元の描画位置に移動
			x += cx;
			y += cy;
		};
	//回転の中心を短形の中心点にした場合
	float cx = dx + dw * 0.5f;
	float cy = dy + dh * 0.5f;
	rotete(x0, y0, cx, cy, angle);
	rotete(x1, y1, cx, cy, angle);
	rotete(x2, y2, cx, cy, angle);
	rotete(x3, y3, cx, cy, angle);

	//スクリーン座標系からNDCへの変換
	x0 = 2.0f * x0 / viewport.Width - 1.0f;
	y0 = 1.0f - 2.0f * y0 / viewport.Height;
	x1 = 2.0f * x1 / viewport.Width - 1.0f;
	y1 = 1.0f - 2.0f * y1 / viewport.Height;
	x2 = 2.0f * x2 / viewport.Width - 1.0f;
	y2 = 1.0f - 2.0f * y2 / viewport.Height;
	x3 = 2.0f * x3 / viewport.Width - 1.0f;
	y3 = 1.0f - 2.0f * y3 / viewport.Height;

	render(immediate_context, dx, dy, dw, dh, r, g, b, a, angle, 0, 0,
		static_cast<float>(texture2d_desc.Width),
		static_cast<float>(texture2d_desc.Height));
}

void sprite_batch::render(
	ID3D11DeviceContext* immediate_context, 
	float dx, float dy, float dw, float dh)
{
	render(
		immediate_context,
		dx,dy,		//短形の左上の座標(スクリーン座標系)
		dw,dh,		//短形のサイズ(スクリーン座標系)
		1.0f, 1.0f, 1.0f, 1.0f, 0.0f);
}

void sprite_batch::begin(ID3D11DeviceContext* immediate_context)
{
	vertices.clear();
	immediate_context->VSSetShader(vertex_shader.Get(), nullptr, 0);
	immediate_context->PSSetShader(pixel_shader.Get(), nullptr, 0);
	immediate_context->PSSetShaderResources(0, 1, shader_resource_view.GetAddressOf());
}

void sprite_batch::end(ID3D11DeviceContext* immediate_context)
{
	HRESULT hr{ S_OK };
	D3D11_MAPPED_SUBRESOURCE mapped_subresource{};
	hr = immediate_context->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

	size_t vertex_count = vertices.size();
	_ASSERT_EXPR(max_vertices >= vertex_count, "Buffer overflow");

	vertex* data{ reinterpret_cast<vertex*>(mapped_subresource.pData) };
	if (data != nullptr)
	{
		const vertex* p = vertices.data();
		memcpy_s(data, max_vertices * sizeof(vertex), p, vertex_count * sizeof(vertex));
	}
	immediate_context->Unmap(vertex_buffer.Get(), 0);
	UINT stride{ sizeof(vertex) };
	UINT offset{ 0 };
	immediate_context->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);
	immediate_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	immediate_context->IASetInputLayout(input_layout.Get());
	immediate_context->Draw(static_cast<UINT>(vertex_count), 0);
}

//基準解像度の設定
void sprite_batch::SetLogicalSize(DirectX::XMFLOAT2 size)
{
	logical_size = size;
	is_active = true;
}
