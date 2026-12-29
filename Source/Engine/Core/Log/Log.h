#pragma once

#include "LogSystem.h"
#include "LogEntry.h"

//通常ログ
#define LOG_NORMAL(categories, ...) \
	do { \
		LogSystem::Instance().AddLog(Importance::Normal, __FILE__, __LINE__, categories, __VA_ARGS__); \
	} while (0)

//成功ログ
#define LOG_SUCCESS(categories, ...) \
	do { \
		LogSystem::Instance().AddLog(Importance::Success, __FILE__, __LINE__, categories, __VA_ARGS__); \
	} while (0)

//警告ログ
#define LOG_WARNING(categories, ...) \
	do { \
		LogSystem::Instance().AddLog(Importance::Warning, __FILE__, __LINE__, categories, __VA_ARGS__); \
	} while (0)

//エラーログ
#define LOG_ERROR(categories, ...) \
	do { \
		LogSystem::Instance().AddLog(Importance::Error, __FILE__, __LINE__, categories, __VA_ARGS__); \
	} while (0)