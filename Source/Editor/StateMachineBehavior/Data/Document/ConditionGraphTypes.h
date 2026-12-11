#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"
#include <vector>

namespace EditorGraph
{
	//条件ノードの種類
	enum class ConditionNodeType : uint8_t
	{
		None,			//無し
		CompareInt,		//Int比較
		CompareFloat,	//float比較
		CompareBool,	//bool比較
		AND,			//And条件
		OR,				//Or条件
		Result			//結果
	};

	//条件ノード情報
	struct ConditionNodeData
	{
		NodeGraph::NodeId id;	//ノードID
		ConditionNodeType type;	//条件ノードの種類
		NodeGraph::ParamMap params;		//パラメータ辞書

		ConditionNodeData()
		{
			id = NodeGraph::InvalidNodeId;
			type = ConditionNodeType::None;
			params = {};
		}
	};

	//条件リンク情報
	struct ConditionLinkData
	{
		NodeGraph::LinkId id;				//リンクID
		NodeGraph::NodeId from_node_id;	//遷移元ノードID
		NodeGraph::NodeId to_node_id;		//遷移先ノードID

		ConditionLinkData()
		{
			id = NodeGraph::InvalidLinkId;
			from_node_id = NodeGraph::InvalidNodeId;
			to_node_id = NodeGraph::InvalidNodeId;
		}
	};

	using ConditionNodeList = std::vector<ConditionNodeData>;	//条件ノード配列
	using ConditionLinkList = std::vector<ConditionLinkData>;	//条件リンク配列
}