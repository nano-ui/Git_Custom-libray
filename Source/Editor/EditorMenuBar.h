#pragma once
#include <string>
#include <vector>

class ObjectEditor;

class EditorMenuBar
{
public:
	//登録情報
	struct RegisterInfo
	{
		std::string menu_name;	//メニュー名
		bool* is_open;			//開閉フラグ

		RegisterInfo()
		{
			menu_name = "";
			is_open = nullptr;
		}
	};

public:
	//コンストラクタ
	EditorMenuBar();

	//デストラクタ
	~EditorMenuBar();

	//初期化処理
	void Initialize();

	//エディタ登録
	void RegisterEditor(const RegisterInfo& info);

	//Gui描画
	void RenderGui(ObjectEditor* object_editor);

private:
	std::vector<RegisterInfo>register_list;	//登録リスト
};

