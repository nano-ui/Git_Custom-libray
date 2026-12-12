#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"

#include <cstdint>
#include <string>

//エディタグラフ情報
namespace EditorGraph
{
	//グラフの種類
	enum class GraphType :uint8_t
	{
		StateMachine,	//階層型ステートマシン
		BehaviorTree,	//ビヘイビアツリー
		ConditionGraph	//遷移条件評価グラフ
	};

	//ルートノードを導入したら削除する
	constexpr NodeGraph::NodeId RootParentId = 0;

	//HSM と BT で共通・実装ステップ2で置き換えを検討
	//アクションノード情報
	struct ActionNodeData
	{
		NodeGraph::NodeId id;		//ノードID
		std::string type;			//ノードの種類名
		NodeGraph::ParamMap params;	//パラメータマップ

		ActionNodeData()
		{
			id = NodeGraph::InvalidNodeId;
			type = "";
			params = {};
		}
	};
}