//
//  YTS.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "YTS.h"

#include <android/log.h>
#include <stdarg.h>
#include <stdio.h>

bool YTS::XYGAME_LOG_ALL = false;

/////////////// Logging ///////////////

void YTS::XYLOGI(const char* i_format, ...)
{
	if (!XYGAME_LOG_ALL)
		return;

	char buffer[0x10000];
	va_list args;
	va_start(args, i_format);
	vsnprintf(buffer, sizeof(buffer) - 1, i_format, args);
	va_end(args);
	__android_log_print(ANDROID_LOG_INFO, "xyGameTvControl", "%s", buffer);
}

void YTS::XYLOGD(const char* i_format, ...)
{
	if (!XYGAME_LOG_ALL)
		return;

	char buffer[0x10000];
	va_list args;
	va_start(args, i_format);
	vsnprintf(buffer, sizeof(buffer) - 1, i_format, args);
	va_end(args);
	__android_log_print(ANDROID_LOG_DEBUG, "xyGameTvControl", "%s", buffer);
}

void YTS::XYLOGE(const char* i_format, ...)
{
	if (!XYGAME_LOG_ALL)
		return;

	char buffer[0x10000];
	va_list args;
	va_start(args, i_format);
	vsnprintf(buffer, sizeof(buffer) - 1, i_format, args);
	va_end(args);
	__android_log_print(ANDROID_LOG_ERROR, "xyGameTvControl", "%s", buffer);
}

void YTS::XYLOG(int i_priority, const char* i_format, ...)
{
	if (!XYGAME_LOG_ALL)
		return;

	char buffer[0x10000];
	va_list args;
	va_start(args, i_format);
	vsnprintf(buffer, sizeof(buffer) - 1, i_format, args);
	va_end(args);
	__android_log_print(i_priority, "xyGameTvControl", "%s", buffer);
}

void YTS::XYLOGONLINE(const char* i_format, ...)
{
	char buffer[0x10000];
	va_list args;
	va_start(args, i_format);
	vsnprintf(buffer, sizeof(buffer) - 1, i_format, args);
	va_end(args);
	__android_log_print(ANDROID_LOG_DEBUG, "xyGameTvControl", "%s", buffer);
}
