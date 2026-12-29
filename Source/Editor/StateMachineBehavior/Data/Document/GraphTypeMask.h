#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Utility\BitmaskOperators.h"

#include <cstdint>

//グラフのビット演算関係のみを置く

namespace EditorGraph
{
	//グラフ種別のマスク
	enum class GraphTypeMask :uint8_t
	{
		None = 0,	//無し
		StateMachine	= 1 << 0,	//ステートマシン
		BehaviorTree	= 1 << 1,	//ビヘイビアツリー
		ConditionGraph	= 1 << 2,	//遷移条件
	};
}
template<>struct EnableBitmaskOperators<EditorGraph::GraphTypeMask> : std::true_type {};

namespace EditorGraph
{
	//グラフ種別をマスクに変換
	constexpr GraphTypeMask ToGraphTypeMask(GraphType type)
	{
		auto mask = static_cast<std::underlying_type_t<GraphType>>(type);
		mask = (1 << mask);
		return static_cast<GraphTypeMask>(mask);
	}
	//マスクの中に指定したグラフ種別が含まれているか確認
	constexpr bool HasGraphType(GraphTypeMask mask, GraphType type)
	{
		GraphTypeMask type_mask = ToGraphTypeMask(type);
		return ((mask & type_mask) != GraphTypeMask::None);
	}
	static_assert(ToGraphTypeMask(GraphType::StateMachine) == GraphTypeMask::StateMachine, "GraphTypeMaskに新しいグラフ種別を追加しているか確認してください");
	static_assert(ToGraphTypeMask(GraphType::BehaviorTree) == GraphTypeMask::BehaviorTree, "GraphTypeMaskに新しいグラフ種別を追加しているか確認してください");
	static_assert(ToGraphTypeMask(GraphType::ConditionGraph) == GraphTypeMask::ConditionGraph, "GraphTypeMaskに新しいグラフ種別を追加しているか確認してください");
}
