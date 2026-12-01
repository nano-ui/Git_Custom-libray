#pragma once

#include <memory>
#include <wrl.h>
#include <d3d11.h>
#include <DirectXMath.h>

#include "Scene.h"

class sprite_batch;
class Camera;
class SkyBox;
class Light;
class UIButton;

class SceneTitle : public Scene
{
public:
	//コンストラクタ
	SceneTitle();

	//デストラクタ
	~SceneTitle();

	//初期化
	void Initialize()override;

	//終了化
	void Finalize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//描画処理
	void Render(float elapsed_time)override;

	//ImGuiデバッグ描画
	void RenderGui()override;

private:
	std::shared_ptr<UIButton> ui_button;		//UIボタン
	std::unique_ptr<Camera> camera;				//カメラクラス
	std::unique_ptr<sprite_batch> title_sprite;	//タイトルロゴ
	std::unique_ptr<sprite_batch> start_sprite;	//スタートロゴ
	std::unique_ptr<SkyBox> skybox;				//スカイボックスクラス
	std::unique_ptr<Light> light;				//ライト管理

	DirectX::XMFLOAT2 screen_size;				//ウィンドウサイズ
	DirectX::XMFLOAT2 title_pos;				//タイトル位置
	DirectX::XMFLOAT4 color;					//画像の色
	float angle;								//画像の角度
	DirectX::XMFLOAT2 logo_size;				//ロゴの大きさ
	DirectX::XMFLOAT2 logo_pos;					//ロゴの座標

	static constexpr float logical_screen_width = 1280.0f; //ゲームの設計上の基本横幅
	static constexpr float logical_screen_height = 720.0f; //ゲームの設計上の基本縦幅
};

 