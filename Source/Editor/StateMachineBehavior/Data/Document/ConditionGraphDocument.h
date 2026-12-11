#pragma once
#include "GraphDocumentBase.h"
#include "ConditionGraphTypes.h"

namespace EditorGraph
{
	class ConditionGraphDocument : public EditorGraph::GraphDocumentBase
	{
	public:
		//コンストラクタ
		ConditionGraphDocument(NodeGraph::AssetId id = NodeGraph::InvalidAssetId);

		//デストラクタ
		~ConditionGraphDocument()override;

		//リセット
		void Reset()override;

	public:
		//ノードを追加
		void AddNode(const ConditionNodeData& node);

		//リンクを追加
		void AddLink(const ConditionLinkData& link);

		//ノードを削除
		void RemoveNode(NodeGraph::NodeId target_node_id);

		//リンクを削除
		void RemoveLink(NodeGraph::LinkId target_link_id);

	public:
		//ノード情報を検索
		ConditionNodeData* FindConditionNodeData(NodeGraph::NodeId target_node_id);

		//ノード情報を検索(読み取り専用)
		const ConditionNodeData* FindConditionNodeData(NodeGraph::NodeId target_node_id)const;

		//リンク情報を検索
		ConditionLinkData* FindConditionLinkData(NodeGraph::LinkId target_link_id);

		//リンク情報を検索(読み取り専用)
		const ConditionLinkData* FindConditionLinkData(NodeGraph::LinkId target_link_id)const;

	public:
		//終点IDの取得
		NodeGraph::NodeId GetResultId()const;

		//終点IDの設定
		void SetResultId(NodeGraph::NodeId id);

		//ノード配列の取得
		const ConditionNodeList& GetNodeList()const;

		//リンク配列の取得
		const ConditionLinkList& GetLinkList()const;

	private:
		NodeGraph::NodeId result_id;				//終点ID
		ConditionNodeList node_list;	//ノード配列
		ConditionLinkList link_list;	//リンク配列
	};
}
