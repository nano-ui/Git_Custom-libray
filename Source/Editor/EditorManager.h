#pragma once

#include"EditorTabBar.h"

#include <memory>

class ObjectEditor;
class ContentBrowserEditor;
class StateMachineGraphEditor;
class AnimationSequencerEditor;
class EditorMenuBar; 
class ModelPreviewWindow;
class Camera;
class CollisionManager;
class ColliderAttachmentEditor;
class LogEditor;
class ScenePreviewWindow;
namespace EditorGraph { class NodeCatalog; class NodeCatalogDebugWindow; }

struct ID3D11DeviceContext;

class EditorManager
{
public:
	//コンストラクタ
	EditorManager();

	//デストラクタ
	~EditorManager();

	//各種エディタの初期化
	void Initialize();

	//更新処理
	void Update(float elapsed_time);

	//Gui描画、レイアウト構築
	void RenderGui();

	//プレビュー用のフレームバッファに3Dモデルをレンダリング
	void RenderPreviews(ID3D11DeviceContext* immediate_context);

	//シーンプレビューの描画先を設定
	void BeginSceneRender(ID3D11DeviceContext* context);

	//シーンプレビューの描画先を解除
	void EndSceneRender(ID3D11DeviceContext* context);

	//現在ゲーム画面がアクティブかどうかを返す
	bool IsGameViewportActive() const { return active_scene_type == EditorSceneType::LevelEditor; }

private:
	std::unique_ptr<EditorGraph::NodeCatalog> node_catalog;					//ノードカタログ
	std::unique_ptr<EditorGraph::NodeCatalogDebugWindow> debug_windou;		//ノードカタログのデバッグウィンドウ
	std::unique_ptr<ObjectEditor> object_editor;							//オブジェクトエディタ
	std::unique_ptr<StateMachineGraphEditor> state_graph_editor;			//ステートマシンエディタ
	std::unique_ptr<AnimationSequencerEditor> animation_sequencer_editor;	//アニメーションシーケンサエディタ
	std::unique_ptr<EditorMenuBar> menu_bar;								//メニューバーエディタ
	std::unique_ptr<ContentBrowserEditor> content_browser_editor;			//コンテンツブラウザエディタ
	std::unique_ptr<ModelPreviewWindow> model_preview_window;				//モデルプレビュー
	std::unique_ptr<ColliderAttachmentEditor> collider_attachment_editor;	//コライダーアタッチメントエディタ
	std::unique_ptr<EditorTabBar> tab_bar;									//アセットタブバー
	std::unique_ptr<LogEditor> log_editor;									//ログエディタ
	std::unique_ptr<ScenePreviewWindow> scene_preview_window;				//シーンプレビューウィンドウ
	EditorSceneType active_scene_type;										//現在アクティブなエディタ画面の種類
	Camera* active_camera = nullptr;										//アクティブカメラ
	CollisionManager* collision_manager = nullptr;							//コリジョンマネージャー
};

