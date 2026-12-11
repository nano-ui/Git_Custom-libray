#pragma once
#include <string>
#include <variant>
#include <unordered_map>
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"

//パラメータの型だけを入れる

namespace NodeGraph
{
	using ParamValue = std::variant<int, float, bool, NodeGraph::NodeId, NodeGraph::LinkId, NodeGraph::NodeTypeId, NodeGraph::AssetId, std::string>;	//可変パラメータ値の汎用型
	using ParamMap = std::unordered_map<std::string, ParamValue>;				//パラメータ名をキーとした辞書
}

