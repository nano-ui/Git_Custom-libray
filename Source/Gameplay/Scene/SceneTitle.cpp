#include "SceneTitle.h"
#include "SceneManager.h"
#include "SceneGame.h"
#include "Engine\Graphics\Renderers\sprite_batch.h"
#include "Engine\Graphics\Renderers\Graphics.h"
#include "Engine\UI\UIButton.h"
#include "SceneLoading.h"
#include "Engine\Core\misc.h"
#include "Engine\Core\Input.h"
#include "Engine\Graphics\Resources\Light.h"
#include "Engine/Camera/StandCamera.h"
#include "Engine/Graphics/Shaders/SkyBox.h"
#include "Utility\ConvertUtility.h"

#include <Engine\Core\MacroTracy.h>
#include <cmath>

//コンストラクタ
SceneTitle::SceneTitle()
{
	screen_size.x = 1000.0f;
	screen_size.y = 350.0f;
	title_pos.x = 150.0f;
	title_pos.y = 15.0f;
	logo_size = { 300.0f,150.0f };
	logo_pos = { 500.0f,350.0f };
	color = { 1.0f,1.0f,1.0f,1.0f };
	angle = 0.0f;

	title_base_y = title_pos.y;
	title_float_timer = 0.0f;
	title_float_speed = default_title_float_speed;
	title_float_amplitude = default_title_float_amplitude;
}

//デストラクタ
SceneTitle::~SceneTitle()
{
	//Finalize();
}

//初期化
void SceneTitle::Initialize()
{
	//画像読み込み
	ID3D11Device* device = Graphics::Instance().GetDevice();
	title_sprite = std::make_unique<sprite_batch>(device, L"Data/Sprite/Title/Title.png", 1);
	title_sprite->SetLogicalSize({ logical_screen_width,logical_screen_height });
	ui_button = std::make_shared<UIButton>();
	ui_button->SetLogicalSize({ logical_screen_width,logical_screen_height });
	ui_button->SetPosition(logo_pos);
	ui_button->SetSize(logo_size);
	ui_button->SetSizeMultiplier(1.1f);
	ui_button->Initialize(device, L"Data/Sprite/UI/StartLogo.png");
	skybox = std::make_unique<SkyBox>();
	skybox->Initialize(
		Graphics::Instance().GetDevice(),
		L"Data/Sprite/SkyTexture/skybox.dds",			//背景用のキューブマップテクスチャ
		L"Data/Sprite/SkyTexture/diffuse_iem.dds",		//IBL用の拡散反射テクスチャ
		L"Data/Sprite/SkyTexture/specular_pmrem.dds",	//IBL用の鏡面反射テクスチャ
		L"Data/Sprite/SkyTexture/lut_ggx.dds"			//IBL用のルックアップテーブル
	);
	light = std::make_unique<Light>();

	camera = std::make_unique<StandCamera>();
	camera->Initialize();
}

//終了化
void SceneTitle::Finalize()
{
	if (title_sprite) title_sprite.reset();
	light.reset();
	camera.reset();
	skybox.reset();
}

//更新処理
void SceneTitle::Update(float elapsed_time)
{
	if (camera)
	{
		camera->Update(elapsed_time);
	}

	UpdateTitleFloating(elapsed_time);

	if (GetAsyncKeyState('Z') & 0x8000 || ui_button->GetClickedFlag())
	{
		std::unique_ptr<SceneGame> game_scene = std::make_unique<SceneGame>();
		std::unique_ptr<SceneLoading> loading_scene = std::make_unique<SceneLoading>(std::move(game_scene));
		SceneManager::Instance().ChangeScene(std::move(loading_scene));
	}

	DirectX::XMFLOAT4 init_light_dir = { -0.5f, -1.0f, 0.5f, 0.0f };
	if (light)
	{
		light->SetDirection(init_light_dir);
	}
	DirectX::XMFLOAT2 mouse_pos = ConvertUtility::ConvertScreenToLogical(
		{Input::Instance().GetMousePosX(),Input::Instance().GetMousePosY()},
		{static_cast<float>(Graphics::Instance().GetCurrentWidth()),static_cast<float>(Graphics::Instance().GetCurrentHeight())},
		{ logical_screen_width,logical_screen_height },
		Graphics::Instance().GetHwnd());
	ui_button->Update(mouse_pos);
}

//描画処理
void SceneTitle::Render(float elapsed_time)
{
	BS_PROFILE_FUNCTION();

	ID3D11DeviceContext* context = Graphics::Instance().GetContext();
	auto states = Graphics::Instance().GetPipelineStates();

	// サンプラーステートの設定
	context->PSSetSamplers(0, 1, states->GetSamplerState(0).GetAddressOf());
	context->PSSetSamplers(1, 1, states->GetSamplerState(1).GetAddressOf());
	context->PSSetSamplers(2, 1, states->GetSamplerState(2).GetAddressOf());

	// シーン定数バッファの更新
	scene_constants constants{};
	constants.view_projection = camera->GetViewProjectionMatrix();
	constants.light_direction = light->GetDirection();
	constants.camera_position = camera->GetPosition();
	constants.light_color = { 1.0f, 1.0f, 1.0f, 1.0f };
	constants.ambient_color = { 1.0f, 1.0f, 1.0f, 1.0f };
	Graphics::Instance().UpdateSceneConstantBuffer(constants);

	// スカイボックス描画（不透明・ブレンド無効）
	const float blend_factor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	context->OMSetBlendState(states->GetBlendState(0).Get(), blend_factor, 0xFFFFFFFF);
	skybox->BindIblTextures(context);
	skybox->Render(context);

	// 2Dタイトルロゴ描画（アルファブレンド有効・深度テスト無効・背面カリング無効）
	if (title_sprite)
	{
		context->OMSetBlendState(states->GetBlendState(1).Get(), blend_factor, 0xFFFFFFFF);
		context->OMSetDepthStencilState(states->GetDepthStenceilState(0).Get(), 0);
		context->RSSetState(states->GetRasterizerState(2).Get());

		title_sprite->begin(context);
		title_sprite->render(
			context,
			title_pos.x, title_pos.y,
			screen_size.x, screen_size.y,
			color.x, color.y, color.z, color.w,
			angle
		);
		title_sprite->end(context);

		ui_button->Render(context);
	}



#ifdef USE_IMGUI
	RenderGui();
#endif // USE_IMGUI
}

//ImGuiデバッグ描画
void SceneTitle::RenderGui()
{
#ifdef USE_IMGUI
	if (ImGui::Begin("Title Debug"))
	{
		if (ImGui::CollapsingHeader("SceneTitle", ImGuiTreeNodeFlags_None))
		{
			ImGui::DragFloat("TitlePosX", &title_pos.x, 0.1f);
			ImGui::DragFloat("TitleBasePosY", &title_base_y, 0.1f);
			ImGui::DragFloat("TitleFloatSpeed", &title_float_speed, 0.1f, 0.0f, 20.0f);
			ImGui::DragFloat("TitleFloatAmplitude", &title_float_amplitude, 0.5f, 0.0f, 200.0f);
			ImGui::DragFloat2("Size", &screen_size.x, 0.1f);
			ImGui::ColorEdit4("TitleColor", &color.x);
			ImGui::SliderFloat("Angle", &angle, 0.0f, 360.0f);

			ImGui::DragFloat2(u8"スタートロゴ座標", &logo_pos.x, 0.1f);
			ImGui::DragFloat2(u8"スタートロゴサイズ", &logo_size.x, 0.1f);
		}
		ui_button->RenderGui();
	}
	if (camera)
	{
		camera->RenderGui();
	}
	ImGui::End();
#endif // DEBUG
}

//タイトルロゴの上下移動を更新する
void SceneTitle::UpdateTitleFloating(float elapsed_time)
{
	//経過時間に速度を掛けてタイマーを進める
	if (elapsed_time < 0.0f)
	{
		OutputDebugStringA("警告: SceneTitle::UpdateTitleFloating に負の elapsed_time が渡されました。\n");
		return;
	}
	title_float_timer += elapsed_time * title_float_speed;

	//数値の肥大化による精度低下を防ぐため 2π でループさせる
	if (title_float_timer >= two_pi)
	{
		title_float_timer = std::fmod(title_float_timer, two_pi);
	}

	//サイン波を使って基準Y座標からのオフセットを計算し反映する
	const float offset_y = std::sinf(title_float_timer) * title_float_amplitude;
	title_pos.y = title_base_y + offset_y;
}


