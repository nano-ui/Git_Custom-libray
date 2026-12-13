#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "Utility\ConvertHash.h"

#include <string_view>

//グラフエディタ上での変換関係のみを置く

namespace NodeGraph
{
	//識別名から種別IDに変換
	constexpr NodeGraph::NodeTypeId ToGraphTypeId(std::string_view name)
	{
		return ConvertHash::CalculateHash(name);
	}
}