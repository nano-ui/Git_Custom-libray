#pragma once
#include "GraphTypes.h"

namespace EditorGraph
{
	//全グラフドキュメントの共通基底クラス
	class GraphDocumentBase
	{
	public:
		//コンストラクタ
		GraphDocumentBase(const GraphType type, const AssetId id = InvalidAssetId)
		{
			graph_type = type;
			asset_id = id;
		}

		//デストラクタ
		virtual ~GraphDocumentBase() = default;

		//初期状態にクリア
		virtual void Reset()
		{
			asset_id = InvalidAssetId;
			editor_layout.clear();
		}

	public:
		//アセットIDの取得
		AssetId GetAssetId()const { return asset_id; }

		//アセットIDの設定
		void SetAseetId(AssetId id) { asset_id = id; }

		//グラフの種類の取得
		GraphType GetGraphType()const { return graph_type; }

		//グラフの種類の設定
		void SetGraphType(GraphType type) { graph_type = type; }

		//レイアウトマップ全体の取得(読み取り専用)
		const EditorLayout& GetEditorLayout() const { return editor_layout; }

		//レイアウトマップ全体の取得
		EditorLayout& GetEditorLayout() { return editor_layout; }

		//指定ノードのレイアウト情報を登録・更新
		void SetNodeLayout(NodeId node_id, const NodeLayout& layout) { editor_layout[node_id] = layout; }

		//指定ノードのレイアウト情報を削除
		void RemoveNodeLayout(NodeId node_id) { editor_layout.erase(node_id); }

	public:
		//指定ノードのレイアウト情報を検索
		NodeLayout* FindNodeLayout(NodeId node_id)
		{
			auto it = editor_layout.find(node_id);
			return (it != editor_layout.end()) ? &it->second : nullptr;
		}

		//指定ノードのレイアウト情報を検索(読み取り専用)
		const NodeLayout* FindNodeLayout(NodeId node_id)const
		{
			auto it = editor_layout.find(node_id);
			return (it != editor_layout.end()) ? &it->second : nullptr;
		}

	private:
		AssetId asset_id;			//アセットID
		GraphType graph_type;		//グラフの種類
		EditorLayout editor_layout;	//レイアウト情報
	};
}

