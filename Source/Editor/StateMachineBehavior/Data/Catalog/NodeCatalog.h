#pragma once
#include "NodeCatalogTypes.h"
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"

#include <unordered_map>
#include <vector>

namespace EditorGraph
{
	class NodeCatalog
	{
	public:
		//コンストラクタ
		NodeCatalog();

		//デストラクタ
		~NodeCatalog();

		//登録
		void Register(NodeDefinition& node_definiton);

		//検索
		NodeDefinition* FindDefinition(NodeGraph::NodeTypeId target_node_type_id);

		//検索(読み取り専用)
		const NodeDefinition* FindDefinition(NodeGraph::NodeTypeId target_node_type_id)const;

	public:
		//グラフ種別ごとの一覧取得
		std::vector<const NodeDefinition*> GetDefinitionByGraphType(GraphType type);

		//グラフ種別ごとの一覧取得(読み取り専用)
		const std::vector<const NodeDefinition*> GetDefinitionByGraphType(GraphType type)const;

	private:
		std::unordered_map<NodeGraph::NodeTypeId, NodeDefinition> node_map;	//ノードの辞書
	};
}
