#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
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
		NodeId id;				//ノードID
		ConditionNodeType type;	//条件ノードの種類
		ParamMap params;		//パラメータ辞書

		ConditionNodeData()
		{
			id = InvalidNodeId;
			type = ConditionNodeType::None;
			params = {};
		}
	};

	//条件リンク情報
	struct ConditionLinkData
	{
		LinkId id;				//リンクID
		NodeId from_node_id;	//遷移元ノードID
		NodeId to_node_id;		//遷移先ノードID

		ConditionLinkData()
		{
			id = InvalidLinkId;
			from_node_id = InvalidNodeId;
			to_node_id = InvalidNodeId;
		}
	};

	using ConditionNodeList = std::vector<ConditionNodeData>;	//条件ノード配列
	using ConditionLinkList = std::vector<ConditionLinkData>;	//条件リンク配列
}