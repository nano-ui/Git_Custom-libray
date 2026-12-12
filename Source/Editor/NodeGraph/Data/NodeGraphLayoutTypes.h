#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include <unordered_map>

//エディタ専用の配置情報だけを置く

namespace NodeGraph
{
	//ノード座標
	struct NodePos
	{
		float x = 0.0f;
		float y = 0.0f;
	};

	//色情報
	struct LayoutColor
	{
		float r = 1.0f;	//赤色
		float g = 1.0f;	//緑色
		float b = 1.0f;	//青色
		float a = 1.0f;	//不透明度
	};

	//レイアウト情報
	struct NodeLayout
	{	
		NodePos pos;			//座標
		LayoutColor link_color;	//リンクの色
	};
	using EditorLayout = std::unordered_map<NodeGraph::NodeId, NodeLayout>;	//ノードIDをキーとしたレイアウト情報マップ
}