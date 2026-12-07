#pragma once
#include <cstdint>
#include <string>
#include <variant>
#include <unordered_map>
#include <DirectXMath.h>

//エディタグラフ情報
namespace EditorGraph
{
	//各種IDの型エイリアス
	using AssetId = uint64_t;	//アセットID
	using NodeId = uint64_t;	//ノードID
	using LinkId = uint64_t;	//リンクID

	constexpr AssetId InvalidAssetId = 0;	//アセットIDの無効値
	constexpr NodeId InvalidNodeId = 0;		//ノードIDの無効値
	constexpr LinkId InvalidLinkId = 0;		//リンクIDの無効値
	constexpr NodeId RootParentId = 0;		//ルート階層ID

	//グラフの種類
	enum class GraphType :uint8_t
	{
		StateMachine,	//階層型ステートマシン
		BehaviorTree,	//ビヘイビアツリー
		ConditionGraph	//遷移条件評価グラフ
	};

	using ParamValue = std::variant<int, float, bool, uint64_t, std::string>;	//可変パラメータ値の汎用型
	using ParamMap = std::unordered_map<std::string, ParamValue>;				//パラメータ名をキーとした辞書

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
		NodeId id;			//ノードID
		std::string type;	//ノードの種類名
		ParamMap params;	//パラメータマップ

		ActionNodeData()
		{
			id = InvalidNodeId;
			type = "";
			params = {};
		}
	};

	using EditorLayout = std::unordered_map<NodeId, NodeLayout>;	//ノードIDをキーとしたレイアウト情報マップ
}