#include "NodeCatalogDebugWindow.h"
#include "Editor\StateMachineBehavior\Data\NodeCatalog.h"
#include "Editor\StateMachineBehavior\Data\GraphTypes.h"

#include <imgui.h>

EditorGraph::NodeCatalogDebugWindow::NodeCatalogDebugWindow()
{
	is_open = false;
	selected_graph_type = GraphType::StateMachine;
	search_buffer[0] = '\0';
}

//デストラクタ
EditorGraph::NodeCatalogDebugWindow::~NodeCatalogDebugWindow() = default;

//表示
void EditorGraph::NodeCatalogDebugWindow::Render(const NodeCatalog& catalog)
{
	if (!is_open)return;
	if (ImGui::Begin("NodeCatalog Debug", &is_open))
	{
		DrawGraphTypeSelector();
		DrawSearchTestArea(catalog);
		DrawDefinitionList(catalog);
	}
	ImGui::End();
}

bool* EditorGraph::NodeCatalogDebugWindow::GetOpenFlagAddress()
{
	return &is_open;
}

//グラフの切り替えタブ
void EditorGraph::NodeCatalogDebugWindow::DrawGraphTypeSelector()
{
	ImGui::BeginTabItem("GraphTypeTabBar", nullptr);


	ImGui::EndTabItem();
}

//ノード名からハッシュ計算
void EditorGraph::NodeCatalogDebugWindow::DrawSearchTestArea(const NodeCatalog& catalog)
{

}

//登録ノード一覧とパラメータ表示
void EditorGraph::NodeCatalogDebugWindow::DrawDefinitionList(const NodeCatalog& catalog)
{

}
