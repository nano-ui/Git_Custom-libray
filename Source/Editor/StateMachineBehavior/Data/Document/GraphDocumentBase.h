#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Editor\NodeGraph\Data\GraphIdGenerator.h"
#include "Editor\NodeGraph\Data\NodeGraphLayoutTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphLinkTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphNodeTypes.h"

#include <vector>

namespace EditorGraph
{
	//全グラフドキュメントの共通基底クラス
	class GraphDocumentBase
	{
	public:
		//コンストラクタ
		GraphDocumentBase(const GraphType type, const NodeGraph::AssetId id = NodeGraph::InvalidAssetId);

		//デストラクタ
		virtual ~GraphDocumentBase();

		//初期状態にクリア
		virtual void Reset();

		//ルートノードの種別IDを取得
		virtual const NodeGraph::NodeTypeId GetRootNodeTypeId();

	public:
		//BT・条件グラフの AddNode などが基底クラスを隠している

		//ノードの追加
		void AddNode(const NodeGraph::NodeData& data);

		//リンクの追加
		void AddLink(const NodeGraph::LinkData& data);

		//ノードの削除
		void RemoveNode(const NodeGraph::NodeData& data);

		//リンクの削除
		void RemoveLink(const NodeGraph::LinkData& data);

	public:
		//指定ノードのレイアウト情報を検索
		NodeGraph::NodeLayout* FindNodeLayout(NodeGraph::NodeId node_id);

		//指定ノードのレイアウト情報を検索(読み取り専用)
		const NodeGraph::NodeLayout* FindNodeLayout(NodeGraph::NodeId node_id)const;

		//指定ノードのノード情報を検索
		NodeGraph::NodeData* FindNodeData(NodeGraph::NodeId node_id);

		//指定ノードのノード情報を検索(読み取り専用)
		const NodeGraph::NodeData* FindNodeData(NodeGraph::NodeId node_id)const;

		//種別IDからノード情報の検索
		NodeGraph::NodeData* FindNodeType(NodeGraph::NodeTypeId node_type_id);

		//指定リンクのリンク情報を検索
		NodeGraph::LinkData* FindLinkData(NodeGraph::LinkId link_id);

		//指定リンクのリンク情報を検索(読み取り専用)
		const NodeGraph::LinkData* FindLinkData(NodeGraph::LinkId link_id)const;

	public:
		//ルートを存在する状態にする
		void EnsureRootExists();

	public:

		//アセットIDの取得
		NodeGraph::AssetId GetAssetId()const;

		//アセットIDの設定
		void SetAssetId(NodeGraph::AssetId id);

		//グラフの種類の取得
		GraphType GetGraphType()const;

		//グラフの種類の設定
		void SetGraphType(GraphType type);

		//レイアウトマップ全体の取得(読み取り専用)
		const NodeGraph::EditorLayout& GetEditorLayout() const;

		//レイアウトマップ全体の取得
		NodeGraph::EditorLayout& GetEditorLayout();

		//ノード情報配列の取得
		const std::vector<NodeGraph::NodeData>& GetNodeDataList()const;

		//リンク情報配列の取得
		const std::vector<NodeGraph::LinkData>& GetLinkDataList()const;

		//指定ノードのレイアウト情報を登録・更新
		void SetNodeLayout(NodeGraph::NodeId node_id, const NodeGraph::NodeLayout& layout);

		//指定ノードのレイアウト情報を削除
		void RemoveNodeLayout(NodeGraph::NodeId node_id);

		//ID発行クラスを取得
		NodeGraph::GraphIdGenerator* GetGraphIdGenerator();

		//ID発行クラスを取得(読み取り専用)
		const NodeGraph::GraphIdGenerator* GetGraphIdGenerator()const;

	private:
		NodeGraph::GraphIdGenerator id_generator;	//IDの発行

	private:
		NodeGraph::AssetId asset_id;						//アセットID
		GraphType graph_type;								//グラフの種類
		NodeGraph::EditorLayout editor_layout;				//レイアウト情報
		std::vector<NodeGraph::LinkData> link_data_list;	//リンク情報配列
		std::vector<NodeGraph::NodeData> node_data_list;	//ノード情報配列
	};
}

