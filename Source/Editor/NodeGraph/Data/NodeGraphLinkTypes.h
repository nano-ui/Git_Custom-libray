#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"

#include <cstdint>

//リンクの実物の型のみを置く

namespace NodeGraph
{
	using PinNumber = uint8_t;	//ピン番号

	//どのノードの何番目のピンかを指し示す
	struct PinMark
	{
		NodeId pin_node_id = InvalidNodeId;		//ノードID
		PinNumber pin_number = 0;				//ピン番号
	};

	//リンク情報
	struct LinkData
	{
		LinkId id = InvalidLinkId;	//リンクID
		PinMark from_pin;			//始点
		PinMark to_pin;				//終点
		ParamMap params = {};		//パラメータ情報辞書
	};
}