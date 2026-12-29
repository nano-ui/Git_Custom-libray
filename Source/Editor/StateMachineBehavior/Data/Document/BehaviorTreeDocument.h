#pragma once
#include "GraphDocumentBase.h"
#include "BehaviorTreeTypes.h"

#include <unordered_set>

namespace EditorGraph
{
	class BehaviorTreeDocument : public EditorGraph::GraphDocumentBase
	{
	public:
		//コンストラクタ
		BehaviorTreeDocument(NodeGraph::AssetId id = NodeGraph::InvalidAssetId);

		//デストラクタ
		~BehaviorTreeDocument()override;

		//リセット
		void Reset()override;

	public:
		//ノード追加
		void AddNode(const BehaviorNodeData& node);

		//リンク追加
		void AddLink(const BehaviorLinkVariant& link);

	public:
		//ビヘイビアノードを検索
		BehaviorNodeData* FindBehaviorNodeData(const NodeGraph::NodeId target_node_id);

		//ビヘイビアノードを検索(読み取り専用)
		const BehaviorNodeData* FindBehaviorNodeData(const NodeGraph::NodeId target_node_id)const;

		//ビヘイビアリンクを検索
		BehaviorLinkVariant* FindBehaviorLinkData(const NodeGraph::LinkId target_link_id);

		//ビヘイビアリンクを検索(読み取り専用)
		const BehaviorLinkVariant* FindBehaviorLinkData(const NodeGraph::LinkId target_link_id)const;

	public:
		//ビヘイビアノードを削除
		void RemoveNode(const NodeGraph::NodeId target_node_id);

		//ビヘイビアリンクを削除
		void RemoveLink(const NodeGraph::LinkId target_link_id);

	private:
		//サブツリー再帰削除
		void RemoveNodeRecursive(const NodeGraph::NodeId target_node_id, std::unordered_set<NodeGraph::NodeId>& visited);

	public:
		//ルートノードの取得
		NodeGraph::NodeId GetRootNodeId()const;

		//ルートノードの設定
		void SetRootNodeId(const NodeGraph::NodeId node_id);

		//ビヘイビアノード配列を取得
		const BehaviorNodeList& GetBehaviorNodeList()const;

		//ビヘイビアリンク配列を取得
		const BehaviorLinkList& GetBehaviorLinkList()const;

	private:
		NodeGraph::NodeId root_node_id;	//ルートノードのID
		BehaviorNodeList nodes;	//ビヘイビアノード配列
		BehaviorLinkList links;	//ビヘイビアリンク配列
	};
}

