#include "LogFilter.h"
#include "LogEntry.h"

#include <Windows.h>

//コンストラクタ
LogFilter::LogFilter()
{
	Reset();
}

//デストラクタ
LogFilter::~LogFilter() = default;

//表示対象判定
bool LogFilter::PassFilter(const LogEntry& log) const
{
	//重要度チェック
	switch (log.importance)
	{
	case Importance::Normal:	if (!show_normal)	return false; break;
	case Importance::Success:	if (!show_success)	return false; break;
	case Importance::Warning:	if (!show_warning)	return false; break;
	case Importance::Error:		if (!show_error)	return false; break;
	default:
		OutputDebugStringA("[LogFilter 警告] PassFilter: 未知の Importance が検出されました。\n");
		break;
	}

	if (show_all_categories)return true;
	if (log.category_ids.empty())return false;

	//カテゴリチェック
	for (uint32_t enabled_id : enabled_category_ids)
	{
		//値を検索(見つからない場合は探索範囲の終端を返す)
		auto it = std::find(log.category_ids.begin(), log.category_ids.end(), enabled_id);
		//探索範囲の終端なら未発見
		if (it == log.category_ids.end())return false;
	}

	return true;
}

//リセット
void LogFilter::Reset()
{
	show_normal = true;
	show_success = true;
	show_warning = true;
	show_error = true;

	show_all_categories = true;
	enabled_category_ids.clear();
	filter_version++;
}

//絞り込み対象判定
bool LogFilter::IsCategoryEnabled(uint32_t category_id) const
{
	return enabled_category_ids.find(category_id) != enabled_category_ids.end();
}

//絞り込み対象のID追加・削除
void LogFilter::SetCategoryEnabled(uint32_t category_id, bool enabled)
{
	//追加
	if (enabled)enabled_category_ids.insert(category_id);
	//削除
	else enabled_category_ids.erase(category_id);
	filter_version++;
}
