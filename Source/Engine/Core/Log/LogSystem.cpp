#include "LogSystem.h"
#include "RingBuffer.h"
#include "LogCategoryManager.h"
#include "LogEntry.h"
#include "Engine\Core\high_resolution_timer.h"

#include <Windows.h>
#include <cstdarg>

//コンストラクタ
LogSystem::LogSystem()
{
	log_category_manager = std::make_unique<LogCategoryManager>();
	ring_buffer = std::make_unique<RingBuffer<LogEntry>>(max_log_capacity);
	timer = std::make_unique<high_resolution_timer>();
}

//デストラクタ
LogSystem::~LogSystem() = default;

//シングルトン
LogSystem& LogSystem::Instance()
{
	static LogSystem instance;
	return instance;
}

//ログを追加
void LogSystem::AddLog(
	Importance importance,
	const char* file,
	int line,
	const std::vector<std::string>& categorys,
	const char* format,
	...)
{
	if (!format)
	{
		OutputDebugStringA("[LogSystem::AddLog 警告] フォーマット文字列が nullptr です。\n");
		return;
	}

	constexpr size_t formatted_buffer_size = 1024;
	char buffer[formatted_buffer_size];

	va_list args;
	va_start(args, format);
	int result = vsnprintf(buffer, formatted_buffer_size, format, args);
	va_end(args);

	if (result < 0)
	{
		OutputDebugStringA("[LogSystem::AddLog エラー] 文字列のフォーマットに失敗しました。\n");
		return;
	}

	//新規ログの生成・追加
	LogEntry new_log;
	new_log.importance = importance;
	new_log.message = buffer;
	new_log.file = file;
	new_log.line = line;
	new_log.timestamp_seconds = timer->current_time_stamp();

	//カテゴリ文字列をIDに変換して格納
	new_log.category_ids.reserve(categorys.size());
	for (const auto& cat_name : categorys)
	{
		uint32_t id = log_category_manager->GetOrCreateCategory(cat_name);
		if (id != LogCategoryManager::invalid_category_id)
		{
			new_log.category_ids.push_back(id);
		}
	}

	ring_buffer->Add(new_log);
	log_version++;
}

//ログ件数を取得
size_t LogSystem::GetLogCount() const
{
	return ring_buffer->Size();
}

//指定インデックスのログを取得
const LogEntry& LogSystem::GetLog(size_t index) const
{
	static const LogEntry empty_entry;	//空のバッファ

	//登録件数以上か判定
	if (index >= ring_buffer->Size())
	{
		OutputDebugStringA("[LogSystem::GetLog] 指定されたインデックスが範囲外です。\n");
		return empty_entry;
	}
	return ring_buffer->At(index);
}

//カテゴリマネージャーの参照取得
LogCategoryManager& LogSystem::GetCategoryManager()
{
	return *log_category_manager.get();
}

//ログを全削除
void LogSystem::Clear()
{
	ring_buffer->Clear();
	log_version++;
}