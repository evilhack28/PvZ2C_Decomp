#pragma once

#include <string>
#include <vector>

class GameUtils
{
public:
	static std::string getPackageName();
	static std::string getWritablePath();
	static unsigned char* getFileData(const std::string& i_fileName, const char* i_mode, unsigned long* i_size);
	static std::vector<std::string> split(const std::string& i_str, const std::string& i_delim);
};
