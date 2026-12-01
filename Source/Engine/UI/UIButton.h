#pragma once
#include <memory>
#include <string>
#include <DirectXMath.h>

class sprite_batch;
struct ID3D11DeviceContext;
struct ID3D11Device;

class UIButton
{
public:
	//コンストラクタ
	UIButton();

	//デストラクタ
	~UIButton();

	//初期化
	void Initialize(ID3D11Device* device, const wchar_t* file_path, int max_count = 1);

	//更新
	void Update(DirectX::XMFLOAT2 mouse_pos);

	//描画
	void Render(ID3D11DeviceContext* context);

	//Gui表示
	void RenderGui();

public:
	//座標の取得
	DirectX::XMFLOAT2 GetPosition()const { return position; }

	//座標の設定
	void SetPosition(const DirectX::XMFLOAT2 pos) { position = pos; }

	//サイズの取得
	DirectX::XMFLOAT2 GetSize()const { return image_size; }

	//サイズの設定
	void SetSize(const DirectX::XMFLOAT2 size);

	//色の取得
	DirectX::XMFLOAT4 GetColor()const { return image_color; }

	//色の設定
	void SetColor(const DirectX::XMFLOAT4 color) { image_color = color; }

	//角度の取得
	float GetAngle()const { return image_angle; }

	//角度の設定
	void SetAngle(const float angle) { image_angle = angle; }

	//サイズ倍率を設定
	void SetSizeMultiplier(const float multiplier) { size_multiplier = multiplier; }

	//基準解像度の取得
	DirectX::XMFLOAT2 GetLogicalSize()const { return logical_size; }

	//基準解像度の設定
	void SetLogicalSize(const DirectX::XMFLOAT2 size);

	//画像名の取得
	std::string GetImageName()const { return image_name; }

	//ホバーフラグの取得
	bool GetHoveredFlag()const { return is_hovered; }

	//クリックフラグの取得
	bool GetClickedFlag()const { return is_clicked; }

private:
	std::unique_ptr<sprite_batch> sprite;	//画像

private:
	DirectX::XMFLOAT2 position;				//座標
	DirectX::XMFLOAT2 image_size;			//サイズ
	DirectX::XMFLOAT2 logical_size;			//基準解像度
	DirectX::XMFLOAT4 image_color;			//画像の色
	float image_angle;						//角度
	float size_multiplier;					//サイズ倍率
	DirectX::XMFLOAT2 save_size;			//元のサイズ
	std::string image_name;					//画像名
	bool is_hovered;						//ホバーフラグ
	bool is_clicked;						//クリックフラグ
};

