#include "SceneGame.h"
#include "Gameplay/GameObjects/ObjectManager.h"
#include "Engine\Graphics\Renderers\Graphics.h"
#include "Engine\Graphics\Device\framebuffer.h"
#include "Engine/Camera/Camera.h"
#include "Engine\Camera\CameraController.h"
#include "Engine/Camera/FreeCamera.h"
#include "Engine\Graphics\Resources\Light.h"
#include "Engine\Graphics\Renderers\ShapeRenderer.h"
#include "Editor\EditorManager.h"
#include "Editor\EditorMediator.h"
#include "Engine/Collision/CollisionManager.h"
#include "Engine/Collision/CollisionExperiment.h"
#include "Engine\Graphics\Resources\AnimationManager.h"
#include "Gameplay/GameObjects/Character/Character.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\GameObjects\System\Commander.h"
#include "Engine/Graphics/Shaders/SkyBox.h"
#include "SceneManager.h"
#include "Gameplay\GameObjects\Character\Player.h"
#include "Gameplay\GameObjects\Character\Enemy.h"
#include "Gameplay\Components\Tactics\TacticalCommandController.h"
#include "Engine\Graphics\Resources\ModelManager.h"
#include "Editor\Debug\DebugDrawUtility.h"
#include "Serialization\SceneSerializer.h"

#include <imgui.h>
#include <filesystem>
#include <Engine\Core\MacroTracy.h>
#include <Engine\Core\Input.h>

static constexpr int key_pause = VK_SPACE;

//コンストラクタ
SceneGame::SceneGame()
	:object_manager(std::make_unique<ObjectManager>())
	,collision_manager(std::make_unique<CollisionManager>())
{
	ObjectManager::Instance().SetCollisionManager(collision_manager.get());
	EditorMediator::Instance().RegisterCollisionManager(collision_manager.get());
}

//デストラクタ
SceneGame::~SceneGame()
{
	collision_experiment.reset();
}

//非同期読み込み処理
void SceneGame::Load()
{
	BS_PROFILE_FUNCTION();

	//モデル描画用レンダラーの事前生成
	ModelManager::Instance().GetRenderer();

	//エディタ設定から前回開いたシーンJSONを取得し、全オブジェクト・モデルを非同期構築
	SceneSerializer serializer;
	std::string auto_load_path = serializer.LoadEditorConfig();
	if (!auto_load_path.empty() && std::filesystem::exists(auto_load_path))
	{
		if (!serializer.LoadScene(auto_load_path))
		{
			OutputDebugStringA("[SceneGame エラー] Load: シーンJSONからのオブジェクト読み込みに失敗しました。\n");
		}
	}
	else
	{
		OutputDebugStringA("[SceneGame 情報] Load: 読み込み対象のシーンJSONが見つからないためスキップします。\n");
	}

	//その他の重いリソース（SkyBox・各種マネージャー）の生成と読み込み
	collision_experiment = std::make_unique<CollisionExperiment>(collision_manager.get());
	camera_controller = std::make_unique<CameraController>();
	light = std::make_unique<Light>();
	skybox = std::make_unique<SkyBox>();
	skybox->Initialize(
		Graphics::Instance().GetDevice(),
		L"Data/Sprite/SkyTexture/skybox.dds",			//背景用のキューブマップテクスチャ
		L"Data/Sprite/SkyTexture/diffuse_iem.dds",		//IBL用の拡散反射テクスチャ
		L"Data/Sprite/SkyTexture/specular_pmrem.dds",	//IBL用の鏡面反射テクスチャ
		L"Data/Sprite/SkyTexture/lut_ggx.dds"			//IBL用のルックアップテーブル
	);
	commander = std::make_unique<Commander>();
	commander->Initialize();
	ID3D11Device* device = Graphics::Instance().GetDevice();
	shape_renderer = std::make_unique<ShapeRenderer>(device);
	editor_manager = std::make_unique<EditorManager>();
	editor_manager->Initialize();
}

//初期化
void SceneGame::Initialize()
{
	BS_PROFILE_FUNCTION();

	if (camera_controller)
	{
		camera_controller->Initialize();

		//Player の位置を取得するコールバックを登録
		camera_controller->SetTargetPositionGetter([](DirectX::XMFLOAT3& out_pos) -> bool {
			const auto& game_objects = ObjectManager::Instance().GetGameObjects();
			for (const auto& obj : game_objects)
			{
				if (obj && obj->IsActive() && obj->GetClassNameW() == "Player")
				{
					//TransformComponent 経由で位置を取得
					auto transform = obj->GetComponent<TransformComponent>();
					if (transform)
					{
						out_pos = transform->GetPosition();
						return true;
					}
					else
					{
						OutputDebugStringA("[SceneGame 警告] Player オブジェクトに TransformComponent が存在しません。\n");
					}
				}
			}
			OutputDebugStringA("[SceneGame 警告] 追従対象の Player オブジェクトが見つかりません。\n");
			return false;
			});
	}
	DirectX::XMFLOAT4 init_light_dir = { -0.5f, -1.0f, 0.5f, 0.0f };
	if (light)
	{
		light->SetDirection(init_light_dir);
	}
}

//終了化
void SceneGame::Finalize()
{
	debug_shapes.clear();
	if (shape_renderer)
	{
		shape_renderer.reset();
	}
	if (object_manager)
	{
		object_manager.reset();
	}
	if (light)
	{
		light.reset();
	}
	ModelManager::Instance().UnloadUnusedModels();
}

//更新処理
void SceneGame::Update(float elapsed_time)
{
	BS_PROFILE_FUNCTION();
#ifdef USE_IMGUI
	const ImGuiIO& io = ImGui::GetIO();
#endif
	camera_controller->Update(elapsed_time);
	if (editor_manager)editor_manager->Update(elapsed_time);
	if (Input::Instance().IsKeyTrigger(key_pause))
	{
		bool next_pause_state = !SceneManager::Instance().IsPaused();
		SceneManager::Instance().SetPauseState(next_pause_state);

		if (camera_controller)
		{
			if (next_pause_state)
			{
				camera_controller->SetCameraMode(CameraMode::Free);
			}
			else
			{
				camera_controller->SetCameraMode(CameraMode::Follow);
			}
		}
		else
		{
			OutputDebugStringA("[SceneGame 警告] ポーズ切り替え時に camera_controller が nullptr です。\n");
		}
	}
	commander->Update(elapsed_time);
	if (SceneManager::Instance().IsPaused())
	{
		return;
	}
	if (object_manager)
	{
		object_manager->Update(elapsed_time);
		AnimationManager::Instance().Update();
	}
	if (collision_manager)collision_manager->ExecuteCollision();
}

//描画処理
void SceneGame::Render(float elapsed_time)
{
	BS_PROFILE_FUNCTION();

	//描画に必要なコンテキストとリソースの取得およびF1キーによるエディタ表示切り替え
	Camera* current_camera = camera_controller ? camera_controller->GetCamera().get() : nullptr;
	ID3D11DeviceContext* context = Graphics::Instance().GetContext();
	auto states = Graphics::Instance().GetPipelineStates();
	framebuffer* shadow_fb = Graphics::Instance().GetShadowFramebuffer();

//#ifdef USE_IMGUI
	if (Input::Instance().IsKeyTrigger(VK_F1))
	{
		is_editor = !is_editor;
		commander->GetTacticalCommand()->SetScreenFlag(is_editor);
	}
//#endif

	//エディタ表示中かつレベル以外のタブがアクティブな場合のプレビュー・UI描画
	if (!is_editor && editor_manager && !editor_manager->IsGameViewportActive())
	{
		if (current_camera && light)
		{
			scene_constants constants{};
			constants.view_projection = current_camera->GetViewProjectionMatrix();
			constants.light_direction = light->GetDirection();
			constants.camera_position = current_camera->GetPosition();
			constants.light_color = { 1.0f, 1.0f, 1.0f, 1.0f };
			constants.ambient_color = { 1.0f, 1.0f, 1.0f, 1.0f };
			Graphics::Instance().UpdateSceneConstantBuffer(constants);
		}
		else
		{
			OutputDebugStringA("[SceneGame エラー] エディタ描画時に current_camera または light が nullptr です。\n");
		}

		editor_manager->RenderPreviews(context);
		//シーンが映っていないので、頭上の表示を出さない
		DebugDrawUtility::DisableSceneView();

//#ifdef USE_IMGUI
		RenderGui();
		editor_manager->RenderGui();
//#endif
		return;
	}

	//ライト空間変換行列の計算とシャドウマップの生成
	DirectX::XMFLOAT4X4 light_view_projection_matrix{};
	DirectX::XMFLOAT4 light_dir_vector{};

	if (light && current_camera)
	{
		const float k_light_camera_distance = 100.0f;
		const float k_light_near_clip = 0.1f;
		const float k_light_far_clip = 300.0f;

		light_dir_vector = light->GetDirection();
		DirectX::XMFLOAT3 camera_focus = current_camera->GetFocus();
		DirectX::XMVECTOR target_pos = DirectX::XMLoadFloat3(&camera_focus);
		DirectX::XMVECTOR light_pos = DirectX::XMLoadFloat4(&light_dir_vector);
		light_pos = DirectX::XMVectorScale(light_pos, -k_light_camera_distance);
		DirectX::XMMATRIX light_view = DirectX::XMMatrixLookAtLH(
			light_pos,
			target_pos,
			DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
		);
		DirectX::XMMATRIX light_projection = DirectX::XMMatrixOrthographicLH(
			k_shadow_area_size,
			k_shadow_area_size,
			k_light_near_clip,
			k_light_far_clip
		);
		DirectX::XMStoreFloat4x4(&light_view_projection_matrix, light_view * light_projection);
	}

	if (shadow_fb)
	{
		ID3D11ShaderResourceView* null_srv_list[] = { nullptr };
		const UINT k_shader_shadow_srv_slot = 10;
		context->PSSetShaderResources(k_shader_shadow_srv_slot, 1, null_srv_list);
	}

	if (shadow_fb && current_camera && light && object_manager)
	{
		shadow_fb->clear(context, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f);
		shadow_fb->activate(context);

		scene_constants light_scene_constants{};
		light_scene_constants.view_projection = light_view_projection_matrix;
		light_scene_constants.light_view_projection = light_view_projection_matrix;
		light_scene_constants.light_direction = light_dir_vector;
		light_scene_constants.camera_position = current_camera->GetPosition();
		light_scene_constants.light_color = { 1.0f, 1.0f, 1.0f, 1.0f };
		light_scene_constants.ambient_color = { 1.0f, 1.0f, 1.0f, 1.0f };
		Graphics::Instance().UpdateSceneConstantBuffer(light_scene_constants);

		context->OMSetDepthStencilState(states->GetDepthStenceilState(1).Get(), 1);
		context->RSSetState(states->GetRasterizerState(2).Get());

		ID3D11SamplerState* shadow_sampler = Graphics::Instance().GetShadowSamplerState();
		const UINT k_shader_shadow_sampler_slot = 10;
		context->PSSetSamplers(k_shader_shadow_sampler_slot, 1, &shadow_sampler);

		shadow_fb->deactivate(context);
	}

	//エディタ表示時はシーンプレビュー用バッファへ描画先を切り替え
	if (!is_editor && editor_manager)
	{
		editor_manager->BeginSceneRender(context);
	}

	//描画ステート・定数バッファの設定および3Dオブジェクト・スカイボックスの描画
	context->OMSetDepthStencilState(states->GetDepthStenceilState(1).Get(), 1);
	context->RSSetState(states->GetRasterizerState(0).Get());

	ID3D11SamplerState* sampler_p0 = states->GetSamplerState(0).Get();
	ID3D11SamplerState* sampler_p1 = states->GetSamplerState(1).Get();
	ID3D11SamplerState* sampler_p2 = states->GetSamplerState(2).Get();

	context->PSSetSamplers(0, 1, &sampler_p0);
	context->PSSetSamplers(1, 1, &sampler_p1);
	context->PSSetSamplers(2, 1, &sampler_p2);

	if (shadow_fb)
	{
		ID3D11ShaderResourceView* shadow_srv = shadow_fb->shader_resource_views[1].Get();
		ID3D11SamplerState* shadow_sampler = Graphics::Instance().GetShadowSamplerState();
		const UINT k_shader_shadow_srv_slot = 10;
		const UINT k_shader_shadow_sampler_slot = 10;
		context->PSSetShaderResources(k_shader_shadow_srv_slot, 1, &shadow_srv);
		context->PSSetSamplers(k_shader_shadow_sampler_slot, 1, &shadow_sampler);
	}

	scene_constants constants{};
	if (current_camera && light)
	{
		constants.view_projection = current_camera->GetViewProjectionMatrix();
		constants.light_direction = light->GetDirection();
		constants.camera_position = current_camera->GetPosition();
		constants.light_color = { 1.0f, 1.0f, 1.0f, 1.0f };
		constants.ambient_color = { 1.0f, 1.0f, 1.0f, 1.0f };
		constants.light_view_projection = light_view_projection_matrix;
		Graphics::Instance().UpdateSceneConstantBuffer(constants);
	}

	if (skybox)
	{
		skybox->BindIblTextures(context);
	}

	if (object_manager)
	{
		object_manager->Render(context);
	}

	if (collision_experiment)
	{
		collision_experiment->Render(shape_renderer.get());
	}

	if (shape_renderer && current_camera)
	{
		DirectX::XMFLOAT4X4 view_matrix = current_camera->GetView();
		DirectX::XMFLOAT4X4 proj_matrix = current_camera->GetProjection();
		shape_renderer->Render(context, view_matrix, proj_matrix);
	}
	else
	{
		OutputDebugStringA("[SceneGame 警告] デバッグ描画に必要な shape_renderer または current_camera が無効です。\n");
	}

	if (skybox)
	{
		skybox->Render(context);
	}

	//オフスクリーン描画の解除およびImGuiの描画実行
	if (!is_editor && editor_manager)
	{
		editor_manager->EndSceneRender(context);
		//頭上の表示のために、カメラの行列と「シーンが映っている画面の場所」を伝える
		if (current_camera)
		{
			//ビュー × プロジェクション（ShapeRenderer に渡しているものと同じ行列から作る）
			DirectX::XMFLOAT4X4 view_projection = {};
			DirectX::XMStoreFloat4x4(&view_projection,
				DirectX::XMLoadFloat4x4(&current_camera->GetView()) * DirectX::XMLoadFloat4x4(&current_camera->GetProjection()));

			if (!is_editor && editor_manager)
			{
				//エディタ表示中：シーンはプレビューの画像の中に映る
				const DirectX::XMFLOAT2 preview_pos = EditorMediator::Instance().GetWindowPos();
				const DirectX::XMFLOAT2 preview_size = EditorMediator::Instance().GetWindowSize();
				DebugDrawUtility::SetSceneView(view_projection, ImVec2(preview_pos.x, preview_pos.y), ImVec2(preview_size.x, preview_size.y));
			}
			else
			{
				//全画面：シーンはウィンドウ全体に映る
				const ImGuiViewport* main_viewport = ImGui::GetMainViewport();
				DebugDrawUtility::SetSceneView(view_projection, main_viewport->Pos, main_viewport->Size);
			}
		}
		else
		{
			DebugDrawUtility::DisableSceneView();
		}
	}

//#ifdef USE_IMGUI
	RenderGui();
	if (!is_editor && editor_manager)
	{
		editor_manager->RenderGui();
		commander->RenderGui();
	}
//#endif
}

//ImGuiデバッグ描画
void SceneGame::RenderGui()
{
	if (Input::Instance().IsKeyTrigger(VK_F2))
	{
		is_debug = (is_debug) ? false : true;
	}
	//ゲームオブジェクトのデバッグ描画を実行
	if (object_manager && shape_renderer && is_debug)
	{
		object_manager->RenderDebug(shape_renderer.get());
		commander->RenderDebug(shape_renderer.get());
	}
}