#include "BehaviorTreeDocument.h"
#include "Engine\Core\Log\Log.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"

#include <algorithm>

//コンストラクタ
EditorGraph::BehaviorTreeDocument::BehaviorTreeDocument(NodeGraph::AssetId id)
	:GraphDocumentBase(EditorGraph::GraphType::BehaviorTree, id)
{
	root_node_id = NodeGraph::InvalidNodeId;
}

//デストラクタ
EditorGraph::BehaviorTreeDocument::~BehaviorTreeDocument() = default;

//リセット
void EditorGraph::BehaviorTreeDocument::Reset()
{
	GraphDocumentBase::Reset();
	nodes.clear();
	links.clear();
	root_node_id = NodeGraph::InvalidNodeId;
}

//ノード追加
void EditorGraph::BehaviorTreeDocument::AddNode(const BehaviorNodeData& node)
{
	if (node.id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", node.id);
		return;
	}
	if (FindBehaviorNodeData(node.id))
	{
		LOG_WARNING({ u8"追加" }, u8"ノードIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", node.id);
		return;
	}
	nodes.push_back(node);
	GetGraphIdGenerator()->SyncMaxNodeId(node.id);
}

//リンク追加
void EditorGraph::BehaviorTreeDocument::AddLink(const BehaviorLinkVariant& link)
{
	NodeGraph::LinkId id = std::visit([](const auto& data) {return data.id; }, link);
	if (id == NodeGraph::InvalidLinkId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なリンクIDが設定されています(ID:" NODEGRAPH_FORMAT_LINKID ")", id);
		return;
	}
	if (FindBehaviorLinkData(id))
	{
		LOG_WARNING({ u8"追加" }, u8"リンクIDが重複しています(ID:" NODEGRAPH_FORMAT_LINKID ")", id);
		return;
	}
	links.push_back(link);
	GetGraphIdGenerator()->SyncMaxLinkId(id);
}

//ビヘイビアノードを検索
EditorGraph::BehaviorNodeData* EditorGraph::BehaviorTreeDocument::FindBehaviorNodeData(const NodeGraph::NodeId target_node_id)
{
	if (target_node_id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"設定" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID")", target_node_id);
		return nullptr;
	}
	for (size_t node = 0; node < nodes.size(); ++node)
	{
		if (nodes[node].id == target_node_id)return &nodes[node];
	}
	return nullptr;
}

//ビヘイビアノードを検索(読み取り専用)
const EditorGraph::BehaviorNodeData* EditorGraph::BehaviorTreeDocument::FindBehaviorNodeData(const NodeGraph::NodeId target_node_id) const
{
	if (target_node_id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"設定" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return nullptr;
	}
	for (size_t node = 0; node < nodes.size(); ++node)
	{
		if (nodes[node].id == target_node_id)return &nodes[node];
	}
	return nullptr;
}

//ビヘイビアリンクを検索
EditorGraph::BehaviorLinkVariant* EditorGraph::BehaviorTreeDocument::FindBehaviorLinkData(const NodeGraph::LinkId target_link_id)
{
	for (size_t link = 0; link < links.size(); ++link)
	{
		NodeGraph::LinkId id = std::visit([](const auto& data) {return data.id; }, links[link]);
		if (id == NodeGraph::InvalidLinkId)continue;
		if (id == target_link_id)return &links[link];
	}
	return nullptr;
}

//ビヘイビアリンクを検索(読み取り専用)
const EditorGraph::BehaviorLinkVariant* EditorGraph::BehaviorTreeDocument::FindBehaviorLinkData(const NodeGraph::LinkId target_link_id) const
{
	for (size_t link = 0; link < links.size(); ++link)
	{
		NodeGraph::LinkId id = std::visit([](const auto& data) {return data.id; }, links[link]);
		if (id == NodeGraph::InvalidLinkId)continue;
		if (id == target_link_id)return &links[link];
	}
	return nullptr;
}

//ビヘイビアノードを削除
void EditorGraph::BehaviorTreeDocument::RemoveNode(const NodeGraph::NodeId target_node_id)
{
	//ガード処理
	std::unordered_set<NodeGraph::NodeId> visited = {};
	if (target_node_id == NodeGraph::InvalidNodeId)return;
	if (target_node_id == root_node_id)
	{
		LOG_WARNING({ u8"削除" }, u8"ルートノードを削除しようとしています(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return;
	}
	if (!FindBehaviorNodeData(target_node_id))
	{
		LOG_WARNING({ u8"設定" }, u8"対象のノードが見つかりません(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return;
	}
	RemoveNodeRecursive(target_node_id, visited);
}

//ビヘイビアリンクを削除
void EditorGraph::BehaviorTreeDocument::RemoveLink(const NodeGraph::LinkId target_link_id)
{
	for (size_t link = 0; link < links.size(); ++link)
	{
		NodeGraph::LinkId id = std::visit([](const auto& data) {return data.id; }, links[link]);
		if (id == target_link_id)
		{
			links.erase(links.begin() + link);
			return;
		}
	}
	LOG_WARNING({ u8"削除" }, u8"削除対象のリンクが見つかりませんでした(ID:" NODEGRAPH_FORMAT_LINKID ")", target_link_id);
}

//サブツリー再帰削除
void EditorGraph::BehaviorTreeDocument::RemoveNodeRecursive(const NodeGraph::NodeId target_node_id, std::unordered_set<NodeGraph::NodeId>& visited)
{
	if (visited.find(target_node_id) != visited.end())return;
	visited.insert(target_node_id);
	//子ノードIDの収集
	std::vector<NodeGraph::NodeId> child_ids = {};
	for (size_t link = 0; link < links.size(); ++link)
	{
		NodeGraph::NodeId parent_id = std::visit([](const auto& data) {return data.parent_node_id; }, links[link]);
		if (parent_id == target_node_id)
		{
			NodeGraph::NodeId child_id = std::visit([](const auto& data) {return data.child_node_id; }, links[link]);
			child_ids.push_back(child_id);
		}
	}
	for(size_t id = 0;id < child_ids.size();++id)
	{
		RemoveNodeRecursive(child_ids[id], visited);
	}
	//自分自身のリンク・レイアウト・ノード本体の削除
	std::erase_if(links, [target_node_id](const BehaviorLinkVariant& link)
		{
			return std::visit([target_node_id](const auto& data) 
				{
					return data.parent_node_id == target_node_id || data.child_node_id == target_node_id; 
				}, link
			);
		}
	);
	RemoveNodeLayout(target_node_id);
	std::erase_if(nodes, [target_node_id](const BehaviorNodeData& node) {return node.id == target_node_id; });
}

//ルートノードの取得
NodeGraph::NodeId EditorGraph::BehaviorTreeDocument::GetRootNodeId() const
{
	return root_node_id;
}

//ルートノードの設定
void EditorGraph::BehaviorTreeDocument::SetRootNodeId(const NodeGraph::NodeId node_id)
{
	if (node_id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"設定" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", node_id);
		return;
	}
	root_node_id = node_id;
	GetGraphIdGenerator()->SyncMaxNodeId(node_id);
}

//ビヘイビアノード配列を取得
const EditorGraph::BehaviorNodeList& EditorGraph::BehaviorTreeDocument::GetBehaviorNodeList() const
{
	return nodes;
}

//ビヘイビアリンク配列を取得
const EditorGraph::BehaviorLinkList& EditorGraph::BehaviorTreeDocument::GetBehaviorLinkList() const
{
	return links;
}
