#include "AssetRegistry.h"
#include "Engine\Core\Log\Log.h"
#include "Utility\ConvertUtility.h"
#include "Editor\StateMachineBehavior\Data\Serializer\GraphSerializer.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"

#include <filesystem>

//コンストラクタ
EditorGraph::AssetRegistry::AssetRegistry() = default;
//デストラクタ
EditorGraph::AssetRegistry::~AssetRegistry() = default;

//登録
void EditorGraph::AssetRegistry::RegisterAsset(NodeGraph::AssetId id, MetaInfo& meta_info)
{
	//ガード処理
	if (id == NodeGraph::InvalidAssetId)
	{
		LOG_WARNING({ u8"引数" }, u8"無効なアセットIDが設定されています(ID:" NODEGRAPH_FORMAT_ASSETID ")", id);
		return;
	}
	//パスの変換と正規化
	meta_info.path = ConvertUtility::ConvertRelativePath(meta_info.path);
	meta_info.path = ConvertUtility::NormalizationOfPathStrings(meta_info.path);
	//重複・上書き時の整合性確認
	const MetaInfo* new_info = FindMetaInfo(id);
	if (new_info)
	{
		RemoveAsset(id);
	}
	new_info = FindMetaInfo(meta_info.path);
	if (new_info)
	{
		RemoveAsset(new_info->path);
	}
	//登録
	asset_map[id] = meta_info;
	normalize_path_map[meta_info.path] = id;
}

//一括登録
void EditorGraph::AssetRegistry::RegisterBulkAsset(const std::string& folder_path)
{
	//ガード処理
	std::error_code error;
	if (folder_path.empty())
	{
		LOG_WARNING({ u8"引数" }, u8"渡されたパスが空です");
		return;
	}
	if (!std::filesystem::is_directory(folder_path, error))
	{
		LOG_WARNING({ u8"フォルダ" }, u8"ディレクトリ上に存在しないフォルダパスを渡しています(パス:%s)", folder_path.c_str());
		return;
	}
	if (error)
	{
		LOG_ERROR({ u8"フォルダ" }, u8"%s", error.message().c_str());
		return;
	}
	//再帰走査と .json フィルタリング
	GraphSerializer serializer;
	error.clear();
	for (const auto& entry : std::filesystem::recursive_directory_iterator(
		folder_path,
		std::filesystem::directory_options::skip_permission_denied,
		error))
	{
		if (error)
		{
			LOG_WARNING({ u8"再帰走査" }, u8"%s", error.message().c_str());
			return;
		}
		if (entry.is_regular_file(error) || entry.path().extension() != ".json")continue;
		MetaInfo info = {};
		//ヘッダ軽量読込と単体登録の呼び出し
		if (!serializer.LoadMetaInfo(entry.path().string(), info))continue;
		RegisterAsset(info.id, info);
	}
}

//IDから削除
void EditorGraph::AssetRegistry::RemoveAsset(NodeGraph::AssetId id)
{
	//検索
	auto found = asset_map.find(id);
	if (found == asset_map.end())
	{
		LOG_WARNING({ u8"削除" }, u8"削除対象のIDが登録されていませんでした(ID:" NODEGRAPH_FORMAT_ASSETID ")", id);
		return;
	}
	//削除
	std::string remove_path = ConvertUtility::NormalizationOfPathStrings(found->second.path);
	normalize_path_map.erase(remove_path);
	asset_map.erase(id);
}

//パスから削除
void EditorGraph::AssetRegistry::RemoveAsset(const std::string& path)
{
	//検索
	std::string remove_path = ConvertUtility::ConvertRelativePath(path);
	remove_path = ConvertUtility::NormalizationOfPathStrings(remove_path);
	auto found = normalize_path_map.find(remove_path);
	if (found == normalize_path_map.end())
	{
		LOG_WARNING({ u8"削除" }, u8"削除対象のパスが登録されていませんでした(パス:%s)", path.c_str());
		return;
	}
	asset_map.erase(found->second);
	normalize_path_map.erase(remove_path);
}

//すべて削除
void EditorGraph::AssetRegistry::Clear()
{
	asset_map.clear();
	normalize_path_map.clear();
}

//メタ情報の検索・取得
const EditorGraph::MetaInfo* EditorGraph::AssetRegistry::FindMetaInfo(NodeGraph::AssetId id)
{
	auto found = asset_map.find(id);
	if (found != asset_map.end())
	{
		return &found->second;
	}
	return nullptr;
}

//メタ情報の検索・取得
const EditorGraph::MetaInfo* EditorGraph::AssetRegistry::FindMetaInfo(const std::string& path)
{
	std::string target_path = ConvertUtility::ConvertRelativePath(path);
	target_path = ConvertUtility::NormalizationOfPathStrings(target_path);
	auto path_found = normalize_path_map.find(target_path);
	if (path_found != normalize_path_map.end())
	{
		return FindMetaInfo(path_found->second);
	}
	return nullptr;
}

//グラフ種別ごとの一覧取得
const std::vector<EditorGraph::MetaInfo> EditorGraph::AssetRegistry::GetGraphTypeMetaInfo(GraphType type)const
{
	std::vector<MetaInfo> info_list = {};
	for (auto& [id, info] : asset_map)
	{
		if (info.type == type)
		{
			info_list.push_back(info);
		}
	}
	return info_list;
}

//IDの登録済み判定
bool EditorGraph::AssetRegistry::IsRegisterAsset(NodeGraph::AssetId id) const
{
	auto found = asset_map.find(id);
	if (found != asset_map.end())return true;
	return false;
}

//IDでのリンク切れ判定
bool EditorGraph::AssetRegistry::BrokenLinkCheck(NodeGraph::AssetId id) const
{
	auto found = asset_map.find(id);
	if (found == asset_map.end())
	{
		return true;
	}
	return BrokenLinkCheck(found->second.path);
}

//パスでのリンク切れ判定
bool EditorGraph::AssetRegistry::BrokenLinkCheck(const std::string& path) const
{
	if (path.empty())return true;
	std::error_code error;
	if (std::filesystem::exists(path, error))
	{
		return false;
	}
	return true;
}
