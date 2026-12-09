#include "AssetRegistry.h"

//登録
void EditorGraph::AssetRegistry::RegisterAsset(AssetId id, const MetaInfo& meta_info) const
{

}

//一括登録
void EditorGraph::AssetRegistry::RegisterBulkAsset(const std::string& folder_path) const
{

}

//IDから削除
void EditorGraph::AssetRegistry::RemoveAsset(AssetId id)
{

}

//パスから削除
void EditorGraph::AssetRegistry::RemoveAsset(const std::string& path)
{

}

//すべて削除
void EditorGraph::AssetRegistry::Clear()
{

}

//メタ情報の検索・取得
const EditorGraph::AssetRegistry::MetaInfo* EditorGraph::AssetRegistry::FindMetaInfo(AssetId id)
{
	return nullptr;
}

//メタ情報の検索・取得
const EditorGraph::AssetRegistry::MetaInfo* EditorGraph::AssetRegistry::FindMetaInfo(const std::string& path)
{
	return nullptr;
}

//グラフ種別ごとの一覧取得
const std::vector<EditorGraph::AssetRegistry::MetaInfo> EditorGraph::AssetRegistry::GetGraphTypeMetaInfo(GraphType type)
{
	return std::vector<MetaInfo>();
}

//IDの登録済み判定
bool EditorGraph::AssetRegistry::IsRegisterAsset(AssetId id) const
{
	return false;
}

//IDでのリンク切れ判定
bool EditorGraph::AssetRegistry::BrokenLinkCheck(AssetId id) const
{
	return false;
}

//パスでのリンク切れ判定
bool EditorGraph::AssetRegistry::BrokenLinkCheck(const std::string& path) const
{
	return false;
}
