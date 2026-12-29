#include "ConditionGraphDocument.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Engine\Core\Log\Log.h"
#include <algorithm>

//コンストラクタ
EditorGraph::ConditionGraphDocument::ConditionGraphDocument(NodeGraph::AssetId id)
	:GraphDocumentBase(EditorGraph::GraphType::ConditionGraph, id)
{
	result_id = NodeGraph::InvalidNodeId;
}

//デストラクタ
EditorGraph::ConditionGraphDocument::~ConditionGraphDocument() = default;

//リセット
void EditorGraph::ConditionGraphDocument::Reset()
{
	GraphDocumentBase::Reset();
	node_list.clear();
	link_list.clear();
	result_id = NodeGraph::InvalidNodeId;
}

//ノードを追加
void EditorGraph::ConditionGraphDocument::AddNode(const ConditionNodeData& node)
{
	if (node.id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", node.id);
		return;
	}
	if (FindConditionNodeData(node.id))
	{
		LOG_WARNING({ u8"追加" }, u8"設定したノードIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", node.id);
		return;
	}
	node_list.push_back(node);
	GetGraphIdGenerator()->SyncMaxNodeId(node.id);
}

//リンクを追加
void EditorGraph::ConditionGraphDocument::AddLink(const ConditionLinkData& link)
{
	if (link.id == NodeGraph::InvalidLinkId)
	{
		LOG_WARNING({ u8"追加" }, u8"無効なリンクIDが設定されています(ID:" NODEGRAPH_FORMAT_LINKID ")", link.id);
		return;
	}
	if (FindConditionLinkData(link.id))
	{
		LOG_WARNING({ u8"追加" }, u8"設定したリンクIDが重複しています(ID:" NODEGRAPH_FORMAT_LINKID")", link.id);
		return;
	}
	link_list.push_back(link);
	GetGraphIdGenerator()->SyncMaxLinkId(link.id);
}

//ノードを削除
void EditorGraph::ConditionGraphDocument::RemoveNode(NodeGraph::NodeId target_node_id)
{
	//ガード処理
	if (target_node_id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"削除" }, u8"無効なノードIDを持つノードを削除しようとしています(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return;
	}
	if (target_node_id == result_id)
	{
		LOG_WARNING({ u8"削除" }, u8"結果ノードを削除しようとしています(ID:"  NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return;
	}

	//ノードの削除
	bool is_found = false;
	for (size_t node = 0; node < node_list.size(); ++node)
	{
		if (node_list[node].id == target_node_id)
		{
			is_found = true;
			node_list.erase(node_list.begin() + node);
			break;
		}
	}
	if (!is_found)
	{
		LOG_WARNING({ u8"削除" }, u8"削除対象のノードIDが存在しませんでした(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
		return;
	}
	//ノードに付随するリンクなどを削除
	std::erase_if(link_list, [target_node_id](const ConditionLinkData& link)
		{
			return link.from_node_id == target_node_id || link.to_node_id == target_node_id;
		}
	);
	RemoveNodeLayout(target_node_id);
}

//リンクを削除
void EditorGraph::ConditionGraphDocument::RemoveLink(NodeGraph::LinkId target_link_id)
{
	if (target_link_id == NodeGraph::InvalidLinkId)
	{
		LOG_WARNING({ u8"削除" }, u8"無効なリンクIDを持つリンクを削除しようとしています(ID:" NODEGRAPH_FORMAT_LINKID ")", target_link_id);
		return;
	}
	for (size_t link = 0; link < link_list.size(); ++link)
	{
		if (link_list[link].id == target_link_id)
		{
			link_list.erase(link_list.begin() + link);
			return;
		}
	}
	LOG_WARNING({ u8"削除" }, u8"削除対象のリンクIDが存在しませんでした(ID:" NODEGRAPH_FORMAT_LINKID ")", target_link_id);
}

//ノード情報を検索
EditorGraph::ConditionNodeData* EditorGraph::ConditionGraphDocument::FindConditionNodeData(NodeGraph::NodeId target_node_id)
{
	for (size_t node = 0; node < node_list.size(); ++node)
	{
		if (node_list[node].id == NodeGraph::InvalidNodeId)continue;
		if (node_list[node].id == target_node_id)
		{
			return &node_list[node];
		}
	}
	LOG_WARNING({ u8"検索" }, u8"対象ノードIDが見つかりませんでした(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
	return nullptr;
}

//ノード情報を検索(読み取り専用)
const EditorGraph::ConditionNodeData* EditorGraph::ConditionGraphDocument::FindConditionNodeData(NodeGraph::NodeId target_node_id) const
{
	for (size_t node = 0; node < node_list.size(); ++node)
	{
		if (node_list[node].id == NodeGraph::InvalidNodeId)continue;
		if (node_list[node].id == target_node_id)
		{
			return &node_list[node];
		}
	}
	LOG_WARNING({ u8"検索" }, u8"対象ノードIDが見つかりませんでした(ID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
	return nullptr;
}

//リンク情報を検索
EditorGraph::ConditionLinkData* EditorGraph::ConditionGraphDocument::FindConditionLinkData(NodeGraph::LinkId target_link_id)
{
	for (size_t link = 0; link < link_list.size(); ++link)
	{
		if (link_list[link].id == NodeGraph::InvalidLinkId)continue;
		if (link_list[link].id == target_link_id)
		{
			return &link_list[link];
		}
	}
	return nullptr;
}

//リンク情報を検索(読み取り専用)
const EditorGraph::ConditionLinkData* EditorGraph::ConditionGraphDocument::FindConditionLinkData(NodeGraph::LinkId target_link_id) const
{
	for (size_t link = 0; link < link_list.size(); ++link)
	{
		if (link_list[link].id == NodeGraph::InvalidLinkId)continue;
		if (link_list[link].id == target_link_id)
		{
			return &link_list[link];
		}
	}
	return nullptr;
}

//終点IDの取得
NodeGraph::NodeId EditorGraph::ConditionGraphDocument::GetResultId() const
{
	return result_id;
}

//終点IDの設定
void EditorGraph::ConditionGraphDocument::SetResultId(NodeGraph::NodeId id)
{
	if (id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"設定" }, u8"無効なノードIDが設定されています(ID:" NODEGRAPH_FORMAT_NODEID ")", id);
		return;
	}
	result_id = id;
	GetGraphIdGenerator()->SyncMaxNodeId(id);
}

//ノード配列の取得
const EditorGraph::ConditionNodeList& EditorGraph::ConditionGraphDocument::GetNodeList() const
{
	return node_list;
}

//リンク配列の取得
const EditorGraph::ConditionLinkList& EditorGraph::ConditionGraphDocument::GetLinkList() const
{
	return link_list;
}
