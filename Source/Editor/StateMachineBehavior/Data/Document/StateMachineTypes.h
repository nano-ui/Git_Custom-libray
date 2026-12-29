#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include <vector>

namespace EditorGraph
{
	//ステート情報
	struct StateData
	{
		NodeGraph::NodeId id;				//ステートノードID
		NodeGraph::NodeId parent_state_id;	//親ステートノードID
		std::string name;					//ステートノード名
		NodeGraph::AssetId behavior_id;		//ビヘイビアツリーID

		StateData()
		{
			id = NodeGraph::InvalidNodeId;
			parent_state_id = NodeGraph::InvalidNodeId;
			name = "";
			behavior_id = NodeGraph::InvalidAssetId;
		}
	};

	//遷移条件情報
	struct TransitionData
	{
		NodeGraph::LinkId id;					//リンクID
		NodeGraph::NodeId from_state_id;		//遷移元のステートID
		NodeGraph::NodeId to_state_id;			//遷移先のステートID
		NodeGraph::AssetId condition_graph_id;	//遷移条件グラフID

		TransitionData()
		{
			id = NodeGraph::InvalidLinkId;
			from_state_id = NodeGraph::InvalidNodeId;
			to_state_id = NodeGraph::InvalidNodeId;
			condition_graph_id = NodeGraph::InvalidAssetId;
		}
	};

	//階層入退出情報
	struct LayerEntryExit
	{
		NodeGraph::NodeId entry_node_id;	//入場ノードID
		NodeGraph::NodeId exit_node_id;		//退出ノードID

		LayerEntryExit()
		{
			entry_node_id = NodeGraph::InvalidNodeId;
			exit_node_id = NodeGraph::InvalidNodeId;
		}
	};
	using ActionNodeList = std::vector<ActionNodeData>;								//アクションノード配列
	using LayerActionMap = std::unordered_map<NodeGraph::NodeId, ActionNodeList>;	//階層アクションマップ
	using TransitionList = std::vector<TransitionData>;								//遷移配列
	using LayerEntryMap = std::unordered_map<NodeGraph::NodeId, LayerEntryExit>;	//階層マップ
	using ParentMap = std::unordered_map<NodeGraph::NodeId, NodeGraph::NodeId>;		//親マップ
	using ChildMap = std::unordered_map<NodeGraph::NodeId, std::vector<NodeGraph::NodeId>>;	//子供マップ
}
