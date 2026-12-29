#include "LogCategoryManager.h"

#include <Windows.h>

//コンストラクタ
LogCategoryManager::LogCategoryManager()
{
	name_to_id.reserve(16);
	category_names.reserve(16);
}

//デストラクタ
LogCategoryManager::~LogCategoryManager() = default;

//カテゴリ名からIDを取得、未登録なら新規登録
uint32_t LogCategoryManager::GetOrCreateCategory(const std::string& name)
{
	//名前が設定されているか確認
	if (name.empty())
	{
		OutputDebugStringA("[LogCategoryManager 警告] 空のカテゴリ名が指定されました。\n");
		return invalid_category_id;
	}

	//カテゴリ名からIDの検索
	auto it = name_to_id.find(name);
	if (it != name_to_id.end())
	{
		//IDを返す
		return it->second;
	}

	//マップに登録
	const uint32_t new_id = static_cast<uint32_t>(category_names.size());
	category_names.push_back(name);
	name_to_id.emplace(name, new_id);

	return new_id;
}

//IDからカテゴリ名を取得
const std::string& LogCategoryManager::GetCategoryName(uint32_t id) const
{
	//IDとカテゴリ名の紐づけチェック
	if (id >= category_names.size())
	{
		OutputDebugStringA("[LogCategoryManager 警告] 範囲外のカテゴリIDが指定されました。\n");
		return unknown_category_name;
	}

	return category_names[id];
}

//有効なIDか判定
bool LogCategoryManager::IsValidId(uint32_t id) const
{
	return id < category_names.size();
}
