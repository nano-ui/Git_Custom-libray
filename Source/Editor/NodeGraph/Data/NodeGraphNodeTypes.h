#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"

//ノードの実物の型のみを置く

namespace NodeGraph
{
	//ノード情報
	struct NodeData
	{
		NodeId id = InvalidNodeId;				//ノードID
		NodeTypeId type_id = InvalidNodeTypeId;	//ノード種別ID
		ParamMap params = {};					//パラメータ情報
	};
}
