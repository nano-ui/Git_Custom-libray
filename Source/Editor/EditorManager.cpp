#include "EditorManager.h"
#include "ObjectEditor\ObjectEditor.h"
#include "Log\LogEditor.h"
#include "StateMachineEditor\StateMachineGraphEditor.h"
#include "Sequence\AnimationSequencerEditor.h"
#include "EditorMenuBar.h"
#include "ConstentBrowser\ContentBrowserEditor.h"
#include "Engine\Camera\Camera.h"
#include "Engine\Collision\CollisionManager.h"
#include "Preview\ModelPreviewWindow.h"
#include "Editor\Preview\ScenePreviewWindow.h"
#include "Attachment\ColliderAttachmentEditor.h"
#include "EditorMediator.h"
#include "Gameplay\GameObjects\Character\Character.h"
#include "Engine\Core\Input.h"
#include "Editor\StateMachineBehavior\Data\Catalog\NodeCatalog.h"
#include "Editor\StateMachineBehavior\Data\Catalog\StateMachineNodeRegistrar.h"
#include "Editor\StateMachineBehavior\Data\Catalog\BehaviorTreeNodeRegistrar.h"
#include "Editor\StateMachineBehavior\Data\Catalog\ConditionGraphNodeRegistrar.h"
#include "Editor\StateMachineBehavior\UI\NodeCatalogDebugWindow.h"

#include <windows.h>
#include <Engine\Core\MacroTracy.h>

//コンストラクタ
EditorManager::EditorManager()
	:active_scene_type(EditorSceneType::LevelEditor)
{
}

//デストラクタ
EditorManager::~EditorManager()
{
}

//各種エディタの初期化
void EditorManager::Initialize()
{
	BS_PROFILE_FUNCTION();

	//各エディタインスタンスの生成
	model_preview_window = std::make_unique<ModelPreviewWindow>();
	model_preview_window->Initialize();
	object_editor = std::make_unique<ObjectEditor>();
	state_graph_editor = std::make_unique<StateMachineGraphEditor>();
	animation_sequencer_editor = std::make_unique<AnimationSequencerEditor>();
	menu_bar = std::make_unique<EditorMenuBar>();
	content_browser_editor = std::make_unique<ContentBrowserEditor>();
	tab_bar = std::make_unique<EditorTabBar>();
	collider_attachment_editor = std::make_unique<ColliderAttachmentEditor>();
	log_editor = std::make_unique<LogEditor>();
	scene_preview_window = std::make_unique<ScenePreviewWindow>();

	{
		node_catalog = std::make_unique<EditorGraph::NodeCatalog>();
		debug_windou = std::make_unique<EditorGraph::NodeCatalogDebugWindow>();
		EditorGraph::StateMachineNodeRegistrar::RegisterAll(*node_catalog);
		EditorGraph::BehaviorTreeNodeRegistrar::RegisterAll(*node_catalog);
		EditorGraph::ConditionGraphNodeRegistrar::RegisterAll(*node_catalog);
	}

	//メニューバーに登録
	EditorMenuBar::RegisterInfo info = {};
	info.menu_name = u8"ログ";
	info.is_open = log_editor->GetOpenFlagAddress();
	menu_bar->RegisterEditor(info);
	info.menu_name = u8"ノードカタログ確認";
	info.is_open = debug_windou->GetOpenFlagAddress();
	menu_bar->RegisterEditor(info);

	object_editor->Initialize();
	animation_sequencer_editor->Initialize();
	content_browser_editor->Initialize();
	tab_bar->Initialize();
	collider_attachment_editor->Initialize();
	scene_preview_window->Initialize();

	EditorMediator::Instance().RegisterCollisionAttachmentEditor(collider_attachment_editor.get());

	//ModelPreviewWindowの描画パスにコライダーエディタのデバッグ描画をバインド
	model_preview_window->SetExternalDebugRender([this](ShapeRenderer* renderer)
		{
			if (active_scene_type == EditorSceneType::ColliderAttachment && collider_attachment_editor)
			{
				collider_attachment_editor->RenderDebug(renderer, model_preview_window.get());
			}
			else if (active_scene_type == EditorSceneType::AnimationSequencer && animation_sequencer_editor)
			{
				collider_attachment_editor->RenderDebugForSequencer(renderer, model_preview_window.get());
			}
		});

	EditorMediator::Instance().RegisterModelPreviewWindow(model_preview_window.get());
}

//更新処理
void EditorManager::Update(float elapsed_time)
{
	BS_PROFILE_FUNCTION();
	model_preview_window->Update(elapsed_time);
	animation_sequencer_editor->Update(elapsed_time);

	if (active_scene_type == EditorSceneType::ColliderAttachment && collider_attachment_editor)
	{
		collider_attachment_editor->Update(model_preview_window.get());
	}
}

//Gui描画、レイアウト構築
void EditorManager::RenderGui()
{
	BS_PROFILE_FUNCTION();

	Camera* active_camera = EditorMediator::Instance().GetActiveCamera();
	CollisionManager* collision = EditorMediator::Instance().GetCollisionManager();

	menu_bar->RenderGui(object_editor.get());
	active_scene_type = tab_bar->Draw();

	//画面全体のドッキング空間用の設定フラグ構築
	ImGuiViewport* viewport = ImGui::GetMainViewport();

	//タブバーの高さ分、DockSpaceの開始Y座標を下げる補正
	static constexpr float tab_bar_offset_y = 35.0f;
	ImVec2 dockspace_pos = viewport->WorkPos;
	dockspace_pos.y += tab_bar_offset_y;
	ImVec2 dockspace_size = viewport->WorkSize;
	dockspace_size.y -= tab_bar_offset_y;

	ImGui::SetNextWindowPos(dockspace_pos);
	ImGui::SetNextWindowSize(dockspace_size);
	ImGui::SetNextWindowViewport(viewport->ID);

	//ドッキングの背景となるウィンドウのスタイルを設定
	ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
	window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
	window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

	if (active_scene_type == EditorSceneType::LevelEditor ||
		active_scene_type == EditorSceneType::StateMachineEditor)
	{
		window_flags |= ImGuiWindowFlags_NoBackground;
	}

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

	//背景となる親ウィンドウの描画開始
	ImGui::Begin("EditorManagerDockSpaceWindow", nullptr, window_flags);
	ImGui::PopStyleVar(3);

	//ドッキング空間の有効化
	ImGuiIO& io = ImGui::GetIO();

	//ドッキング機能がサポートされているか判定
	if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
	{
		ImGuiID dockspace_id = ImGui::GetID("MyEditorDockSpace");
		ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);
	}
	else
	{
		OutputDebugStringA("Warning: ImGuiConfigFlags_DockingEnable is not set.\n");
	}
	ImGui::End();


	switch (active_scene_type)
	{
	case EditorSceneType::LevelEditor:
	{
		scene_preview_window->RenderGui();
		object_editor->RenderUi(active_camera, collision);
		content_browser_editor->RenderGui();
		break;
	}
	case EditorSceneType::StateMachineEditor:
	{
		Blackboard* target_blackboard = nullptr;
		GameObject* selected_obj = object_editor->GetCurrentSelectObject();
		if (selected_obj)
		{
			EditorMediator::Instance().UpdateViewerSynchronization(selected_obj);
			Character* selected_character = dynamic_cast<Character*>(selected_obj);
			if (selected_character)
			{
				target_blackboard = selected_character->GetBlackboard();
			}
		}
		object_editor->RenderUi(active_camera, collision);
		state_graph_editor->DrawEditor(target_blackboard);
		model_preview_window->RenderGui();
		content_browser_editor->RenderGui();
		break;
	}
	case EditorSceneType::AnimationSequencer:
	{
		animation_sequencer_editor->RenderGui();
		model_preview_window->RenderGui();
		content_browser_editor->RenderGui();
		break;
	}
	case EditorSceneType::ColliderAttachment:
	{
		model_preview_window->RenderGui();
		collider_attachment_editor->RenderGui(model_preview_window.get());
		content_browser_editor->RenderGui();
		break;
	}
	default:
		//OutputDebugStringA("[Error] EditorManager::RenderGui: Unknown active_scene_type detected!\n");
		break;
	}
	log_editor->Render();
	debug_windou->Render(*node_catalog);
}

//プレビュー用のフレームバッファに3Dモデルをレンダリング
void EditorManager::RenderPreviews(ID3D11DeviceContext* immediate_context)
{
	BS_PROFILE_FUNCTION();

	model_preview_window->Render(immediate_context);
}

//シーンプレビューの描画先を設定
void EditorManager::BeginSceneRender(ID3D11DeviceContext* context)
{
	BS_PROFILE_FUNCTION();

	scene_preview_window->BeginRender(context);
}

//シーンプレビューの描画先を解除
void EditorManager::EndSceneRender(ID3D11DeviceContext* context)
{
	BS_PROFILE_FUNCTION();

	scene_preview_window->EndRender(context);
}
