#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"

#include <cstdint>
#include <string>
#include <variant>
#include <unordered_map>
#include <DirectXMath.h>

//エディタグラフ情報
namespace EditorGraph
{
	//グラフの種類
	enum class GraphType :uint8_t
	{
		StateMachine,	//階層型ステートマシン
		BehaviorTree,	//ビヘイビアツリー
		ConditionGraph	//遷移条件評価グラフ
	};

	using ParamValue = std::variant<int, float, bool, uint64_t, std::string>;	//可変パラメータ値の汎用型
	using ParamMap = std::unordered_map<std::string, ParamValue>;				//パラメータ名をキーとした辞書

	//一時的な橋渡し。ステップ2以降で削除
	constexpr NodeGraph::NodeId RootParentId = 0;

	//ノードの見た目情報
	struct NodeLayout
	{
		DirectX::XMFLOAT2 position;		//ノード座標
		DirectX::XMFLOAT4 link_color;	//リンクの色

		NodeLayout()
		{
			position = { 0.0f,0.0f };
			link_color = { 1.0f,1.0f,1.0f,1.0f };
		}
	};

	//アクションノード情報
	struct ActionNodeData
	{
		NodeGraph::NodeId id;			//ノードID
		std::string type;	//ノードの種類名
		ParamMap params;	//パラメータマップ

		ActionNodeData()
		{
			id = NodeGraph::InvalidNodeId;
			type = "";
			params = {};
		}
	};

	using EditorLayout = std::unordered_map<NodeGraph::NodeId, NodeLayout>;	//ノードIDをキーとしたレイアウト情報マップ
}