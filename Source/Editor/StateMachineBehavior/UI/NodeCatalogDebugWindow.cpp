#include "NodeCatalogDebugWindow.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Editor\StateMachineBehavior\Data\Catalog\NodeCatalog.h"
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Utility\ConvertUtility.h"

#include <imgui.h>
#include <array>
#include <vector>
#include <variant>
#include <type_traits>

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
	if (ImGui::Begin(u8"ノードカタログデバッグ", &is_open))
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
	if (ImGui::BeginTabBar("GraphTypeTabBar"))
	{
		struct GraphTabInfo { const char* label; GraphType type; };
		constexpr std::array<GraphTabInfo, 3> tabs =
		{ {
			{u8"ステートマシン",GraphType::StateMachine},
			{u8"ビヘイビアツリー",GraphType::BehaviorTree},
			{u8"コンディション",GraphType::ConditionGraph}
		} };

		for (const auto& tab : tabs)
		{
			if (ImGui::BeginTabItem(tab.label, nullptr))
			{
				selected_graph_type = tab.type;
				ImGui::EndTabItem();
			}
		}
		ImGui::EndTabBar();
	}
}

//ノード名からハッシュ計算
void EditorGraph::NodeCatalogDebugWindow::DrawSearchTestArea(const NodeCatalog& catalog)
{
	ImGui::InputText(u8"ノード名", search_buffer, sizeof(search_buffer));
	if (search_buffer[0] == '\0')
	{
		ImGui::Text(u8"ノード名を入力してください");
		return;
	}
	uint32_t hash = ConvertUtility::CalculateHash(search_buffer);
	const NodeDefinition* find_definition = catalog.FindDefinition(hash);
	if (!find_definition)
	{
		ImGui::TextColored({ 0.8f,0.0,0.0f,1.0f }, u8"未登録です");
		return;
	}
	ImGui::Text("ID:" NODEGRAPH_FORMAT_NODETYPEID , find_definition->type_id);
	ImGui::Text(u8"識別名:%s", find_definition->type_name.c_str());
	ImGui::Text(u8"カテゴリ:%s", find_definition->category.c_str());
	ImGui::Text(u8"表示名:%s", find_definition->display_name.c_str());
	ImGui::Text(u8"説明文:%s", find_definition->description.c_str());
}

//登録ノード一覧とパラメータ表示
void EditorGraph::NodeCatalogDebugWindow::DrawDefinitionList(const NodeCatalog& catalog)
{
	const std::vector<const NodeDefinition*>& list = catalog.GetDefinitionByGraphType(selected_graph_type);
	if (list.empty())return;
	for (size_t n = 0; n < list.size(); ++n)
	{
		const NodeDefinition* def = list[n];
		if (!def)continue;
		ImGui::PushID(def->type_id);
		
		if (ImGui::CollapsingHeader(def->display_name.c_str(), ImGuiTreeNodeFlags_DrawLinesFull))
		{
			ImGui::Text(u8"種別ID:" NODEGRAPH_FORMAT_NODETYPEID , def->type_id);
			ImGui::Text(u8"種別名:%s", def->type_name.c_str());
			ImGui::Separator();
			ImGui::Text(u8"ピン接続ルール");
			ImGui::Text(u8"入力ピン(最小:%d 最大:%d)", def->pin_rule.min_input_pins, def->pin_rule.max_input_pins);
			ImGui::Text(u8"出力ピン(最小:%d 最大:%d)", def->pin_rule.min_output_pins, def->pin_rule.max_output_pins);
			ImGui::Separator();
			if (def->default_params.empty())
			{
				ImGui::Text(u8"初期パラメータ:なし");
			}
			else
			{
				ImGui::Text(u8"【初期パラメータ】");
				for (const auto& [key, value] : def->default_params)
				{
					std::visit([&key](const auto& v)
						{
							using T = std::decay_t<decltype(v)>;
							if constexpr (std::is_same_v<T, int>)ImGui::Text("%s:%d", key.c_str(), v);
							else if constexpr (std::is_same_v<T, float>)ImGui::Text("%s:%.2f", key.c_str(), v);
							else if constexpr (std::is_same_v<T, bool>)ImGui::Text("%s:%s", key.c_str(), (v) ? "true" : "false");
							else if constexpr (std::is_same_v<T, std::string>)ImGui::Text("%s:%s", key.c_str(), v.c_str());
							else ImGui::Text(u8"%s:(未対応の型)", key.c_str());
						}, value
					);
				}
			}
		}
		ImGui::PopID();
	}
}
