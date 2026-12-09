#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include <vector>

namespace EditorGraph
{
	//ステート情報
	struct StateData
	{
		NodeId id;				//ステートノードID
		NodeId parent_state_id;	//親ステートノードID
		std::string name;		//ステートノード名
		AssetId behavior_id;	//ビヘイビアツリーID

		StateData()
		{
			id = InvalidNodeId;
			parent_state_id = InvalidNodeId;
			name = "";
			behavior_id = InvalidAssetId;
		}
	};

	//遷移条件情報
	struct TransitionData
	{
		LinkId id;					//リンクID
		NodeId from_state_id;		//遷移元のステートID
		NodeId to_state_id;			//遷移先のステートID
		AssetId condition_graph_id;	//遷移条件グラフID

		TransitionData()
		{
			id = InvalidLinkId;
			from_state_id = InvalidNodeId;
			to_state_id = InvalidNodeId;
			condition_graph_id = InvalidAssetId;
		}
	};

	//階層入退出情報
	struct LayerEntryExit
	{
		NodeId entry_node_id;	//入場ノードID
		NodeId exit_node_id;	//退出ノードID

		LayerEntryExit()
		{
			entry_node_id = InvalidNodeId;
			exit_node_id = InvalidNodeId;
		}
	};
	using ActionNodeList = std::vector<ActionNodeData>;					//アクションノード配列
	using LayerActionMap = std::unordered_map<NodeId, ActionNodeList>;	//階層アクションマップ
	using StateList = std::vector<StateData>;							//ステート配列
	using TransitionList = std::vector<TransitionData>;					//遷移配列
	using LayerEntryMap = std::unordered_map<NodeId, LayerEntryExit>;	//階層マップ
}
