#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"

namespace EditorGraph
{
	//メタ情報
	struct MetaInfo
	{
		GraphType type;			//グラフ種別
		NodeGraph::AssetId id;				//アセットID
		std::string asset_name;	//アセット名	
		std::string path;		//パス

		MetaInfo()
		{
			type = GraphType::StateMachine;
			id = NodeGraph::InvalidAssetId;
			asset_name = "";
			path = "";
		}
	};
}

