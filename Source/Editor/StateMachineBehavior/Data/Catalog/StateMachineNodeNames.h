#pragma once
#include <string_view>
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"

//ステートマシンのノードの識別名を置く場所

namespace EditorGraph
{
	constexpr std::string_view StateContainerName = "StateMachineTopContainer";	//ステートマシンの最上位の入れ物
}