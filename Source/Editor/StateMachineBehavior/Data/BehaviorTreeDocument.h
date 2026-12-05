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
		BehaviorTreeDocument(AssetId id = InvalidAssetId);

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
		BehaviorNodeData* FindBehaviorNodeData(const NodeId target_node_id);

		//ビヘイビアノードを検索(読み取り専用)
		const BehaviorNodeData* FindBehaviorNodeData(const NodeId target_node_id)const;

		//ビヘイビアリンクを検索
		BehaviorLinkVariant* FindBehaviorLinkData(const LinkId target_link_id);

		//ビヘイビアリンクを検索(読み取り専用)
		const BehaviorLinkVariant* FindBehaviorLinkData(const LinkId target_link_id)const;

	public:
		//ビヘイビアノードを削除
		void RemoveNode(const NodeId target_node_id);

		//ビヘイビアリンクを削除
		void RemoveLink(const LinkId target_link_id);

	private:
		//サブツリー再帰削除
		void RemoveNodeRecursive(const NodeId target_node_id, std::unordered_set<NodeId>& visited);

	public:
		//ルートノードの取得
		NodeId GetRootNodeId()const;

		//ルートノードの設定
		void SetRootNodeId(const NodeId node_id);

		//ビヘイビアノード配列を取得
		const BehaviorNodeList& GetBehaviorNodeList()const;

		//ビヘイビアリンク配列を取得
		const BehaviorLinkList& GetBehaviorLinkList()const;

	private:
		NodeId root_node_id;	//ルートノードのID
		BehaviorNodeList nodes;	//ビヘイビアノード配列
		BehaviorLinkList links;	//ビヘイビアリンク配列
	};
}

