#pragma once
#include "GraphDocumentBase.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"
#include <vector>

namespace EditorGraph
{
	//ビヘイビアノードの種類
	enum class BehaviorNodeCategory : uint8_t
	{
		Root,		//開始ノード
		Composite,	//中間ノード
		Decorator,	//装飾ノード
		Action		//末端ノード
	};

	//ビヘイビアノード情報
	struct BehaviorNodeData
	{
		NodeGraph::NodeId id;						//ノードID
		BehaviorNodeCategory category;	//ノードの種類
		std::string type;				//ノード名
		NodeGraph::ParamMap params;				//パラメータ辞書

		BehaviorNodeData()
		{
			id = NodeGraph::InvalidNodeId;
			category = BehaviorNodeCategory::Root;
			type = "";
			params = {};
		}
	};

	//親子関係リンク情報
	struct BehaviorLinkData
	{
		NodeGraph::LinkId id;				//リンクID
		NodeGraph::NodeId parent_node_id;	//親ノードID
		NodeGraph::NodeId child_node_id;	//子ノードID

		BehaviorLinkData()
		{
			id = NodeGraph::InvalidLinkId;
			parent_node_id = NodeGraph::InvalidNodeId;
			child_node_id = NodeGraph::InvalidNodeId;
		}
	};

	//優先順位リンク情報
	struct OrderLinkData :BehaviorLinkData
	{
		uint32_t order_index;	//優先順位

		OrderLinkData()
		{
			order_index = 0;
		}
	};

	//重み付きリンク情報
	struct WeightLinkData : BehaviorLinkData
	{
		float weight;	//重み

		WeightLinkData()
		{
			weight = 1.0f;
		}
	};

	using BehaviorLinkVariant = std::variant<OrderLinkData, WeightLinkData>;	//リンクの統合型
	using BehaviorNodeList = std::vector<BehaviorNodeData>;						//ビヘイビアノード配列
	using BehaviorLinkList = std::vector<BehaviorLinkVariant>;					//ビヘイビアリンク配列
}