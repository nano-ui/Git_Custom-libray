#include "EditorMenuBar.h"
#include "ObjectEditor\ObjectEditor.h"
#include "Engine\Core\log\Log.h"

#include <imgui.h>
#include <windows.h>

//コンストラクタ
EditorMenuBar::EditorMenuBar()
{
	Initialize();
}

//デストラクタ
EditorMenuBar::~EditorMenuBar() = default;

//初期化処理
void EditorMenuBar::Initialize()
{
	register_list = {};
}

//エディタ登録
void EditorMenuBar::RegisterEditor(const RegisterInfo& info)
{
	//ガード処理
	if (!info.is_open)
	{
		LOG_WARNING({ u8"登録" }, u8"開閉フラグがnullptrです");
		return;
	}
	if (info.menu_name.empty())
	{
		LOG_WARNING({ u8"登録" }, u8"メニュー名が設定されていません");
		return;
	}
	//登録済みか確認
	for (size_t n = 0; n < register_list.size(); ++n)
	{
		const auto& register_info = register_list[n];
		if (register_info.menu_name == info.menu_name)
		{
			LOG_WARNING({ u8"登録" }, u8"同じ名前のエディタが登録されています(名:%s)", info.menu_name.c_str());
			return;
		}
	}
	//登録
	register_list.push_back(info);
}

//メニューバーのGUI描画処理
void EditorMenuBar::RenderGui(ObjectEditor* object_editor)
{
	if (!object_editor)
	{
		OutputDebugStringA("[EditorMenuBar::RenderGui] 引数がnullです。\n");
		return;
	}

	//最上部のメインメニューバーの描画が開始できたか判定
	if (ImGui::BeginMainMenuBar())
	{
		//「ファイル」メニューの展開が選択されたか判定
		if (ImGui::BeginMenu(u8"ファイル"))
		{
			//「シーン保存」が選択されたか判定
			if (ImGui::MenuItem(u8"シーン保存"))
			{
				//オブジェクトエディタのポインタが有効か判定
				object_editor->SaveSceneWithDialog();
			}

			//「シーン読み込み」が選択されたか判定
			if (ImGui::MenuItem(u8"シーン読み込み"))
			{
				//オブジェクトエディタのポインタが有効か判定
				object_editor->LoadSceneWithDialog();
			}

			ImGui::EndMenu();
		}

		ImGui::SameLine();

		//エディタ表示
		if (ImGui::BeginMenu(u8"表示"))
		{
			for (size_t n = 0; n < register_list.size(); ++n)
			{
				RegisterInfo info = register_list[n];
				ImGui::MenuItem(info.menu_name.c_str(), nullptr, info.is_open);
			}
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}
}