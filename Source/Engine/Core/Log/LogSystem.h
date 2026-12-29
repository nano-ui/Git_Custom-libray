#pragma once

#include <vector>
#include <string>
#include <memory>

struct LogEntry;
enum class Importance;

template<typename T>
class RingBuffer;

class LogCategoryManager;
class high_resolution_timer;

class LogSystem
{
public:
	static constexpr size_t max_log_capacity = 1000;	//最大バッファサイズ

private:
	//コンストラクタ
	LogSystem();

	//デストラクタ
	~LogSystem();

public:
	//シングルトン
	static LogSystem& Instance();

	//ログを追加
	void AddLog(
		Importance importance,
		const char* file,
		int line,
		const std::vector<std::string>& categorys,
		const char* format,
		...);

	//ログを全削除
	void Clear();

	//ログ件数を取得
	size_t GetLogCount()const;

	//指定インデックスのログを取得
	const LogEntry& GetLog(size_t index)const;

	//カテゴリマネージャーの参照取得
	LogCategoryManager& GetCategoryManager();

	//ログの変更バージョンを取得
	uint64_t GetLogVersion() const { return log_version; }

private:
	std::unique_ptr<LogCategoryManager> log_category_manager;		//ログのカテゴリ管理
	std::unique_ptr<RingBuffer<LogEntry>> ring_buffer;				//リングバッファ
	std::unique_ptr<high_resolution_timer> timer;					//タイマー
private:
	uint64_t log_version = 0;										//ログ変更検知用バージョン
};

