#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"

namespace NodeGraph
{
	//リンクのパラメータは今は各Documentが持つ(あとで変更)

	using PinMunber = uint8_t;	//ピン番号

	//どのノードの何番目のピンかを指し示す
	struct PinMark
	{
		NodeId id = InvalidNodeId;	//ノードID
		PinMunber pin = 0;			//ピン番号
	};

	//リンク情報
	struct LinkData
	{
		LinkId id = InvalidLinkId;	//リンクID
		PinMark starting_point;		//始点
		PinMark last_stop;			//終点
		
	};
}