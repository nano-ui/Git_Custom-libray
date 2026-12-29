#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

class LogCategoryManager
{
public:
	static constexpr uint32_t invalid_category_id = 0xFFFFFFFF;	//不正カテゴリ値

public:
	//コンストラクタ
	LogCategoryManager();

	//デストラクタ
	~LogCategoryManager();

	//カテゴリ名からIDを取得、未登録なら新規登録
	uint32_t GetOrCreateCategory(const std::string& name);

	//カテゴリ数を取得
	size_t GetCategoryCount()const { return category_names.size(); }

	//IDからカテゴリ名を取得
	const std::string& GetCategoryName(uint32_t id)const;

	//有効なIDか判定
	bool IsValidId(uint32_t id)const;

private:
	std::unordered_map<std::string, uint32_t> name_to_id;	//カテゴリ名とIDのマップ
	std::vector<std::string> category_names;				//カテゴリ名配列
	const std::string unknown_category_name = "Unknown";	//未登録カテゴリ名
};

