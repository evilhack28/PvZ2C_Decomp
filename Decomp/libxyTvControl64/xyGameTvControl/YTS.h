#pragma once

namespace YTS
{
	extern bool XYGAME_LOG_ALL;

	void XYLOGI(const char* i_format, ...);
	void XYLOGD(const char* i_format, ...);
	void XYLOGE(const char* i_format, ...);
	void XYLOG(int i_priority, const char* i_format, ...);
	void XYLOGONLINE(const char* i_format, ...);
}
