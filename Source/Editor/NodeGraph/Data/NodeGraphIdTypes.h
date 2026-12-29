#pragma once
#include <cstdint>

//このhファイルにはIDのみを入れます

//ノードグラフの共通基盤
namespace NodeGraph
{
	using AssetId = uint64_t;		//アセットID
	using NodeId = uint32_t;		//ノードID
	using LinkId = uint32_t;		//リンクID
	using NodeTypeId = uint32_t;	//ノード種別ID
	constexpr AssetId InvalidAssetId = 0;		//アセットIDの無効値
	constexpr NodeId InvalidNodeId = 0;			//ノードIDの無効値
	constexpr LinkId InvalidLinkId = 0;			//リンクIDの無効値
	constexpr NodeTypeId InvalidNodeTypeId = 0;	//ノード種別IDの無効値
}
