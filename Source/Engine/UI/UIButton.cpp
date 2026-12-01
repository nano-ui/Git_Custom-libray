#include "UIButton.h"
#include "Engine\Graphics\Renderers\sprite_batch.h"
#include "Engine\Core\Input.h"

#include "d3d11.h"
#include "imgui.h"

//コンストラクタ
UIButton::UIButton()
{
	position = { 0.0f,0.0f };
	image_size = { 100.0f,100.0f };
	logical_size = { 0.0f,0.0f };
	image_color = { 1.0f,1.0f,1.0f,1.0f };
	image_angle = 0.0f;
	size_multiplier = 1.0f;
	save_size = { 100.0f,100.0f };
	image_name = "";
	is_hovered = false;
	is_clicked = false;
}

//デストラクタ
UIButton::~UIButton() = default;

//初期化
void UIButton::Initialize(ID3D11Device* device, const wchar_t* file_path, int max_count)
{
	sprite = std::make_unique<sprite_batch>(device, file_path, max_count);
	sprite->SetLogicalSize(logical_size);
}

//更新
void UIButton::Update(DirectX::XMFLOAT2 mouse_pos)
{
	is_hovered = false;
	is_clicked = false;
	image_size = save_size;
	if (mouse_pos.x > position.x && mouse_pos.y > position.y)
	{
		if (mouse_pos.x < (position.x + image_size.x) && mouse_pos.y < (position.y + image_size.y))
		{
			is_hovered = true;
			image_size.x *= size_multiplier;
			image_size.y *= size_multiplier;
			if (Input::Instance().IsMouseTrigger(Input::mouse_left))
			{
				is_clicked = true;
			}
		}
	}
	else image_size = save_size;
}

//描画
void UIButton::Render(ID3D11DeviceContext* context)
{
	if (!sprite)return;
	sprite->begin(context);
	sprite->render(
		context,
		position.x, position.y,
		image_size.x, image_size.y,
		image_color.x, image_color.y, image_color.z, image_color.w,
		image_angle
	);
	sprite->end(context);
}

//Gui表示
void UIButton::RenderGui()
{
	if(ImGui::CollapsingHeader(u8"判定UI", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::DragFloat2(u8"座標", &position.x, 0.1f);
		ImGui::DragFloat2(u8"サイズ", &image_size.x, 0.1f);
		ImGui::DragFloat(u8"サイズ倍率", &size_multiplier, 0.1f);
		ImGui::DragFloat(u8"角度", &image_angle, 0.1f);
		ImGui::ColorEdit4(u8"色", &image_color.x);
		ImGui::Text(u8"ホバーフラグ:%s", (is_hovered) ? "true" : "false");
		ImGui::Text(u8"クリックフラグ:%s", (is_clicked) ? "true" : "false");
		ImGui::Text(u8"画像名:%s", &image_name);
		ImGui::Text(u8"基準サイズ(X:%f Y:%f)", logical_size.x, logical_size.y);
	}
}

//サイズの設定
void UIButton::SetSize(const DirectX::XMFLOAT2 size)
{
	image_size = size;
	save_size = image_size;
}

//基準解像度の設定
void UIButton::SetLogicalSize(const DirectX::XMFLOAT2 size)
{
	logical_size = size;
	if (sprite)sprite->SetLogicalSize(logical_size);
}