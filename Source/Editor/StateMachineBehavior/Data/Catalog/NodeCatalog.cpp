#include "NodeCatalog.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Utility\ConvertUtility.h"
#include "Engine\Core\Log\Log.h"

//コンストラクタ
EditorGraph::NodeCatalog::NodeCatalog()
{
	node_map = {};
}

//デストラクタ
EditorGraph::NodeCatalog::~NodeCatalog() = default;

//登録
void EditorGraph::NodeCatalog::Register(NodeDefinition& node_definiton)
{
	if (node_definiton.type_name.empty())
	{
		LOG_WARNING({ u8"登録" }, u8"識別名が空のノード定義は登録できません");
		return;
	}
	node_definiton.type_id = ConvertUtility::CalculateHash(node_definiton.type_name);
	const auto found = node_map.find(node_definiton.type_id);
	if (found != node_map.end())
	{
		LOG_WARNING({ u8"登録" }, u8"既に登録済みの情報です(ID:" NODEGRAPH_FORMAT_NODETYPEID ")", node_definiton.type_id);
		return;
	}
	node_map[node_definiton.type_id] = node_definiton;
}

//検索
EditorGraph::NodeDefinition* EditorGraph::NodeCatalog::FindDefinition(NodeGraph::NodeTypeId target_node_type_id)
{
	auto found = node_map.find(target_node_type_id);
	if (found == node_map.end())
	{
		//見つからない場合は nullptr を返す。ログは出さない
		return nullptr;
	}
	return &found->second;
}

//検索(読み取り専用)
const EditorGraph::NodeDefinition* EditorGraph::NodeCatalog::FindDefinition(NodeGraph::NodeTypeId target_node_type_id) const
{
	auto found = node_map.find(target_node_type_id);
	if (found == node_map.end())
	{
		//見つからない場合は nullptr を返す。ログは出さない
		return nullptr;
	}
	return &found->second;
}

//グラフ種別ごとの一覧取得
std::vector<const EditorGraph::NodeDefinition*> EditorGraph::NodeCatalog::GetDefinitionByGraphType(GraphType type)
{
	std::vector<const NodeDefinition*> result_list = {};
	GraphTypeMask mask = EditorGraph::ToGraphTypeMask(type);
	for (const auto& [id, node] : node_map)
	{
		if (node.target_graphs == mask)
		{
			result_list.push_back(&node);
		}
	}
	return result_list;
}

//グラフ種別ごとの一覧取得(読み取り専用)
const std::vector<const EditorGraph::NodeDefinition*> EditorGraph::NodeCatalog::GetDefinitionByGraphType(GraphType type) const
{
	std::vector<const NodeDefinition*> result_list = {};
	GraphTypeMask mask = EditorGraph::ToGraphTypeMask(type);
	for (const auto& [id, node] : node_map)
	{
		if (node.target_graphs == mask)
		{
			result_list.push_back(&node);
		}
	}
	return result_list;
}
