#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include <unordered_map>

namespace NodeGraph
{
	//ノード座標
	struct NodePos
	{
		float x;
		float y;

		NodePos()
		{
			x = 0.0f;
			y = 0.0f;
		}
	};

	//色情報
	struct LayoutColor
	{
		float r;	//赤色
		float g;	//緑色
		float b;	//青色
		float a;	//不当明度

		LayoutColor()
		{
			r = 1.0f;
			g = 1.0f;
			b = 1.0f;
			a = 1.0f;
		}
	};

	//レイアウト情報
	struct NodeLayout
	{	
		NodePos pos;		//座標
		LayoutColor color;	//色
	};
	using EditorLayout = std::unordered_map<NodeGraph::NodeId, NodeLayout>;	//ノードIDをキーとしたレイアウト情報マップ
}