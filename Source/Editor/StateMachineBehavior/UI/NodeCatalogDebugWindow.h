#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"

namespace EditorGraph
{
	class NodeCatalog;
	struct NodeDefinition;

	class NodeCatalogDebugWindow
	{
	public:
		//コンストラクタ
		NodeCatalogDebugWindow();

		//デストラクタ
		~NodeCatalogDebugWindow();

		//表示
		void Render(const NodeCatalog& catalog);

		//開閉フラグのアドレス取得
		bool* GetOpenFlagAddress();

	private:
		//グラフの切り替えタブ
		void DrawGraphTypeSelector();

		//ノード名からハッシュ計算
		void DrawSearchTestArea(const NodeCatalog& catalog);

		//登録ノード一覧とパラメータ表示
		void DrawDefinitionList(const NodeCatalog& catalog);

	private:
		bool is_open;					//開閉フラグ
		GraphType selected_graph_type;	//選択中のグラフ種別
		char search_buffer[128];		//テキスト入力バッファ
	};
}
