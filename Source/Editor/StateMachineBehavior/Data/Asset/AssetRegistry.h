#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Editor\StateMachineBehavior\Data\Asset\AssetTypes.h"

#include <unordered_map>
#include <string>
#include <cstdint>
#include <vector>

namespace EditorGraph
{
	//アセットIDとファイルパスの対応表
	class AssetRegistry
	{
	public:
		//コンストラクタ
		AssetRegistry();

		//デストラクタ
		~AssetRegistry();

	public:
		//登録
		void RegisterAsset(NodeGraph::AssetId id, MetaInfo& meta_info);

		//一括登録
		void RegisterBulkAsset(const std::string& folder_path);

	public:
		//IDから削除
		void RemoveAsset(NodeGraph::AssetId id);

		//パスから削除
		void RemoveAsset(const std::string& path);

		//すべて削除
		void Clear();

	public:
		//メタ情報の検索・取得
		const MetaInfo* FindMetaInfo(NodeGraph::AssetId id);

		//メタ情報の検索・取得
		const MetaInfo* FindMetaInfo(const std::string& path);

		//グラフ種別ごとの一覧取得
		const std::vector<MetaInfo> GetGraphTypeMetaInfo(GraphType type)const;

	public:
		//IDの登録済み判定
		bool IsRegisterAsset(NodeGraph::AssetId id)const;

		//IDでのリンク切れ判定
		bool BrokenLinkCheck(NodeGraph::AssetId id)const;

		//パスでのリンク切れ判定
		bool BrokenLinkCheck(const std::string& path)const;

	private:
		std::unordered_map<NodeGraph::AssetId, MetaInfo> asset_map;				//アセット辞書
		std::unordered_map<std::string, NodeGraph::AssetId> normalize_path_map;	//正規化済みの辞書
	};
}
