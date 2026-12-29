#pragma once
#include <string_view>

//ステートマシンのノードの識別名を置く場所

namespace EditorGraph
{
	constexpr std::string_view StateMachineTopContainer = "StateMachineTopContainer";	//ステートマシンの最上位の入れ物
	constexpr std::string_view State = "State";			//ステート名
	constexpr std::string_view SubState = "SubState";	//サブステート名
}