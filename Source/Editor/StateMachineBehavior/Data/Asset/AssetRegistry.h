#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"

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
		//メタ情報
		struct MetaInfo
		{
			GraphType type;			//グラフ種別
			std::string asset_name;	//アセット名	
			std::string path;		//パス

			MetaInfo()
			{
				type = GraphType::StateMachine;
				asset_name = "";
				path = "";
			}
		};

	public:
		//コンストラクタ
		AssetRegistry() = default;

		//デストラクタ
		~AssetRegistry() = default;

	public:
		//登録
		void RegisterAsset(AssetId id, const MetaInfo& meta_info)const;

		//一括登録
		void RegisterBulkAsset(const std::string& folder_path)const;

	public:
		//IDから削除
		void RemoveAsset(AssetId id);

		//パスから削除
		void RemoveAsset(const std::string& path);

		//すべて削除
		void Clear();

	public:
		//メタ情報の検索・取得
		const MetaInfo* FindMetaInfo(AssetId id);

		//メタ情報の検索・取得
		const MetaInfo* FindMetaInfo(const std::string& path);

		//グラフ種別ごとの一覧取得
		const std::vector<MetaInfo> GetGraphTypeMetaInfo(GraphType type);

	public:
		//IDの登録済み判定
		bool IsRegisterAsset(AssetId id)const;

		//IDでのリンク切れ判定
		bool BrokenLinkCheck(AssetId id)const;

		//パスでのリンク切れ判定
		bool BrokenLinkCheck(const std::string& path)const;

	private:
		std::unordered_map<AssetId, MetaInfo> asset_map;				//アセット辞書
		std::unordered_map<std::string, AssetId> normalize_path_map;	//正規化済みの辞書
	};
}
