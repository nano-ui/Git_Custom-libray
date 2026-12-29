#pragma once

#include <cstdint>
#include <unordered_set>

struct LogEntry;
enum class Importance;

class LogFilter
{
public:
	static constexpr uint32_t all_categories = 0xFFFFFFFF;	//全カテゴリ表示

public:
	//コンストラクタ
	LogFilter();

	//デストラクタ
	~LogFilter();

	//表示対象判定
	bool PassFilter(const LogEntry& log)const;

	//リセット
	void Reset();

	//通常ログ表示フラグ取得
	bool* GetShowNormalAddress() { return &show_normal; }

	//成功ログ表示フラグ取得
	bool* GetShowSuccessAddress() { return &show_success; }

	//警告ログ表示フラグ取得
	bool* GetShowWarningAddress() { return &show_warning; }

	//エラーログ表示フラグ取得
	bool* GetShowErrorAddress() { return &show_error; }

	//カテゴリ表示フラグ取得
	bool* GetShowAllCategoriesAddress() { return&show_all_categories; }

	//フィルターの変更バージョンを取得
	uint64_t GetFilterVersion() const { return filter_version; }

	//フィルター設定の変更を通知
	void NotifyFilterChanged() { ++filter_version; }

	//絞り込み対象判定
	bool IsCategoryEnabled(uint32_t category_id) const;

	//絞り込み対象のID追加・削除
	void SetCategoryEnabled(uint32_t category_id, bool enabled);

private:
	bool show_normal;			//通常ログ表示フラグ
	bool show_success;			//成功ログ表示フラグ
	bool show_warning;			//警告ログ表示フラグ
	bool show_error;			//エラーログ表示フラグ
	bool show_all_categories;	//カテゴリ表示フラグ
	uint64_t filter_version = 0;						//フィルター変更検知用バージョン

	std::unordered_set<uint32_t> enabled_category_ids;	//絞り込み対象ID群
};

