#include "GraphDocumentBase.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Engine\Core\Log\Log.h"

//コンストラクタ
EditorGraph::GraphDocumentBase::GraphDocumentBase(const GraphType type, const NodeGraph::AssetId id)
	: asset_id(id)
	, graph_type(type)
	, node_data_list({})
	, link_data_list({})
	, id_generator()
{
}

//デストラクタ
EditorGraph::GraphDocumentBase::~GraphDocumentBase() = default;

//初期状態にクリア
void EditorGraph::GraphDocumentBase::Reset()
{
	asset_id = NodeGraph::InvalidAssetId;
	editor_layout.clear();
	id_generator.Reset();
	node_data_list.clear();
	link_data_list.clear();
}

//ノードの追加
void EditorGraph::GraphDocumentBase::AddNode(const NodeGraph::NodeData& data)
{
	if (data.id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", data.id);
		return;
	}
	if (FindNodeData(data.id))
	{
		LOG_WARNING({ u8"追加" }, u8"引数のIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", data.id);
		return;
	}
	node_data_list.push_back(data);
	id_generator.SyncMaxNodeId(data.id);
}

//リンクの追加
void EditorGraph::GraphDocumentBase::AddLink(const NodeGraph::LinkData& data)
{
	if (data.id == NodeGraph::InvalidLinkId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なリンクIDが設定されています(ID:" NODEGRAPH_FORMAT_LINKID ")", data.id);
		return;
	}
	if (FindLinkData(data.id))
	{
		LOG_WARNING({ u8"追加" }, u8"引数のIDが重複しています(ID:" NODEGRAPH_FORMAT_LINKID ")", data.id);
		return;
	}
	link_data_list.push_back(data);
	id_generator.SyncMaxLinkId(data.id);
}

//ノードの削除
void EditorGraph::GraphDocumentBase::RemoveNode(const NodeGraph::NodeData& data)
{
	for (size_t n = 0; n < node_data_list.size(); ++n)
	{
		if (data.id == node_data_list[n].id)
		{
			node_data_list.erase(node_data_list.begin() + n);
			return;
		}
	}
}

//リンクの削除
void EditorGraph::GraphDocumentBase::RemoveLink(const NodeGraph::LinkData& data)
{
	for (size_t n = 0; n < link_data_list.size(); ++n)
	{
		if (data.id == link_data_list[n].id)
		{
			link_data_list.erase(link_data_list.begin() + n);
			return;
		}
	}
}

//指定ノードのレイアウト情報を検索
NodeGraph::NodeLayout* EditorGraph::GraphDocumentBase::FindNodeLayout(NodeGraph::NodeId node_id)
{
	auto it = editor_layout.find(node_id);
	return (it != editor_layout.end()) ? &it->second : nullptr;
}

//指定ノードのレイアウト情報を検索(読み取り専用)
const NodeGraph::NodeLayout* EditorGraph::GraphDocumentBase::FindNodeLayout(NodeGraph::NodeId node_id) const
{
	auto it = editor_layout.find(node_id);
	return (it != editor_layout.end()) ? &it->second : nullptr;
}

//指定ノードのノード情報を検索
NodeGraph::NodeData* EditorGraph::GraphDocumentBase::FindNodeData(NodeGraph::NodeId node_id)
{
	if (node_id == NodeGraph::InvalidNodeId)return nullptr;
	for (size_t n = 0; n < node_data_list.size(); ++n)
	{
		if (node_data_list[n].id == node_id)
		{
			return &node_data_list[n];
		}
	}
	return nullptr;
}

//指定ノードのノード情報を検索(読み取り専用)
const NodeGraph::NodeData* EditorGraph::GraphDocumentBase::FindNodeData(NodeGraph::NodeId node_id) const
{
	if (node_id == NodeGraph::InvalidNodeId)return nullptr;
	for (size_t n = 0; n < node_data_list.size(); ++n)
	{
		if (node_data_list[n].id == node_id)
		{
			return &node_data_list[n];
		}
	}
	return nullptr;
}

//種別IDからノード情報の検索
NodeGraph::NodeData* EditorGraph::GraphDocumentBase::FindNodeType(NodeGraph::NodeTypeId node_type_id)
{
	if (node_type_id == NodeGraph::InvalidNodeTypeId)return nullptr;
	for (size_t n = 0; n < node_data_list.size(); ++n)
	{
		if (node_data_list[n].type_id == node_type_id)
		{
			return &node_data_list[n];
		}
	}
	return nullptr;
}

//指定リンクのリンク情報を検索
NodeGraph::LinkData* EditorGraph::GraphDocumentBase::FindLinkData(NodeGraph::LinkId link_id)
{
	if (link_id == NodeGraph::InvalidLinkId)return nullptr;
	for (size_t n = 0; n < link_data_list.size(); ++n)
	{
		if (link_data_list[n].id == link_id)
		{
			return &link_data_list[n];
		}
	}
	return nullptr;
}

//指定リンクのリンク情報を検索(読み取り専用)
const NodeGraph::LinkData* EditorGraph::GraphDocumentBase::FindLinkData(NodeGraph::LinkId link_id) const
{
	if (link_id == NodeGraph::InvalidLinkId)return nullptr;
	for (size_t n = 0; n < link_data_list.size(); ++n)
	{
		if (link_data_list[n].id == link_id)
		{
			return &link_data_list[n];
		}
	}
	return nullptr;
}

//ルートを存在する状態にする
void EditorGraph::GraphDocumentBase::EnsureRootExists()
{
	NodeGraph::NodeTypeId type_id = GetRootNodeTypeId();
	if (type_id == NodeGraph::InvalidNodeTypeId)return;
	if (FindNodeType(type_id))return;
	NodeGraph::NodeData root_node;
	root_node.id = id_generator.NodeIdGenerate();
	root_node.type_id = type_id;
	root_node.params = {};
	AddNode(root_node);
}

//ルートノードの種別IDを取得
const NodeGraph::NodeTypeId EditorGraph::GraphDocumentBase::GetRootNodeTypeId()
{
	return NodeGraph::InvalidNodeTypeId;
}

//アセットIDの取得
NodeGraph::AssetId EditorGraph::GraphDocumentBase::GetAssetId() const
{
	return asset_id;
}

//アセットIDの設定
void EditorGraph::GraphDocumentBase::SetAssetId(NodeGraph::AssetId id)
{
	asset_id = id;
}

//グラフの種類の取得
EditorGraph::GraphType EditorGraph::GraphDocumentBase::GetGraphType() const
{
	return graph_type;
}

//グラフの種類の設定
void EditorGraph::GraphDocumentBase::SetGraphType(GraphType type)
{
	graph_type = type;
}

//レイアウトマップ全体の取得(読み取り専用)
const NodeGraph::EditorLayout& EditorGraph::GraphDocumentBase::GetEditorLayout() const
{
	return editor_layout;
}

//レイアウトマップ全体の取得
NodeGraph::EditorLayout& EditorGraph::GraphDocumentBase::GetEditorLayout()
{
	return editor_layout;
}

//ノード情報配列の取得
const std::vector<NodeGraph::NodeData>& EditorGraph::GraphDocumentBase::GetNodeDataList() const
{
	return node_data_list;
}

//リンク情報配列の取得
const std::vector<NodeGraph::LinkData>& EditorGraph::GraphDocumentBase::GetLinkDataList() const
{
	return link_data_list;
}

//指定ノードのレイアウト情報を登録・更新
void EditorGraph::GraphDocumentBase::SetNodeLayout(NodeGraph::NodeId node_id, const NodeGraph::NodeLayout& layout)
{
	editor_layout[node_id] = layout;
}

//指定ノードのレイアウト情報を削除
void EditorGraph::GraphDocumentBase::RemoveNodeLayout(NodeGraph::NodeId node_id)
{
	editor_layout.erase(node_id);
}

//ID発行クラスを取得
NodeGraph::GraphIdGenerator* EditorGraph::GraphDocumentBase::GetGraphIdGenerator()
{
	return &id_generator;
}

//ID発行クラスを取得(読み取り専用)
const NodeGraph::GraphIdGenerator* EditorGraph::GraphDocumentBase::GetGraphIdGenerator() const
{
	return &id_generator;
}
