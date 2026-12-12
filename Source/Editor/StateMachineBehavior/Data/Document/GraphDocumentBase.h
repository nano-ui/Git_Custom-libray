#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Editor\NodeGraph\Data\GraphIdGenerator.h"
#include "Editor\NodeGraph\Data\NodeGraphLayoutTypes.h"

namespace EditorGraph
{
	//全グラフドキュメントの共通基底クラス
	class GraphDocumentBase
	{
	public:
		//コンストラクタ
		GraphDocumentBase(const GraphType type, const NodeGraph::AssetId id = NodeGraph::InvalidAssetId)
			: id_generator(), asset_id(id), graph_type(type) 
		{
		}

		//デストラクタ
		virtual ~GraphDocumentBase() = default;

		//初期状態にクリア
		virtual void Reset()
		{
			asset_id = NodeGraph::InvalidAssetId;
			editor_layout.clear();
			id_generator.Reset();
		}

	public:
		//アセットIDの取得
		NodeGraph::AssetId GetAssetId()const { return asset_id; }

		//アセットIDの設定
		void SetAssetId(NodeGraph::AssetId id) { asset_id = id; }

		//グラフの種類の取得
		GraphType GetGraphType()const { return graph_type; }

		//グラフの種類の設定
		void SetGraphType(GraphType type) { graph_type = type; }

		//レイアウトマップ全体の取得(読み取り専用)
		const NodeGraph::EditorLayout& GetEditorLayout() const { return editor_layout; }

		//レイアウトマップ全体の取得
		NodeGraph::EditorLayout& GetEditorLayout() { return editor_layout; }

		//指定ノードのレイアウト情報を登録・更新
		void SetNodeLayout(NodeGraph::NodeId node_id, const NodeGraph::NodeLayout& layout) { editor_layout[node_id] = layout; }

		//指定ノードのレイアウト情報を削除
		void RemoveNodeLayout(NodeGraph::NodeId node_id) { editor_layout.erase(node_id); }

		//ID発行クラスを取得
		NodeGraph::GraphIdGenerator& GetGraphIdGenerator() { return id_generator; }

		//ID発行クラスを取得(読み取り専用)
		const NodeGraph::GraphIdGenerator& GetGraphIdGenerator()const { return id_generator; }

	public:
		//指定ノードのレイアウト情報を検索
		NodeGraph::NodeLayout* FindNodeLayout(NodeGraph::NodeId node_id)
		{
			auto it = editor_layout.find(node_id);
			return (it != editor_layout.end()) ? &it->second : nullptr;
		}

		//指定ノードのレイアウト情報を検索(読み取り専用)
		const NodeGraph::NodeLayout* FindNodeLayout(NodeGraph::NodeId node_id)const
		{
			auto it = editor_layout.find(node_id);
			return (it != editor_layout.end()) ? &it->second : nullptr;
		}

	private:
		NodeGraph::GraphIdGenerator id_generator;	//IDの発行

	private:
		NodeGraph::AssetId asset_id;			//アセットID
		GraphType graph_type;					//グラフの種類
		NodeGraph::EditorLayout editor_layout;	//レイアウト情報
	};
}

