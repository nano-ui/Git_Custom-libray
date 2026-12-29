#pragma once

#include <string>
#include <vector>
#include <cstdint>

//ログ重要度
enum class Importance
{
	None,		//無し
	Normal,		//通常
	Success,	//成功
	Warning,	//警告
	Error		//エラー
};

//ログ情報
struct LogEntry
{
	std::string message;				//メッセージ
	Importance importance;				//ログの重要度
	std::vector<uint32_t> category_ids;	//カテゴリーID配列
	double timestamp_seconds;			//発生時刻
	const char* file;					//ファイル名		
	int line;							//コードの行

	LogEntry()
	{
		message = "";
		importance = Importance::None;
		category_ids = {};
		timestamp_seconds = 0.0f;
		file = nullptr;
		line = 0;
	}
};
