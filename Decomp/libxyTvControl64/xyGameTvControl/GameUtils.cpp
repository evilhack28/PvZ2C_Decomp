//
//  GameUtils.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "GameUtils.h"

#include "PvZ/LawnApp.h"

/////////////// Paths ///////////////

std::string GameUtils::getPackageName()
{
	return gLawnApp->GetPackageName();
}

std::string GameUtils::getWritablePath()
{
	return "/data/data/" + getPackageName() + "/files/";
}

/////////////// Files ///////////////

unsigned char* GameUtils::getFileData(const std::string& i_fileName, const char* i_mode, unsigned long* i_size)
{
	unsigned char* buffer = nullptr;
	if (i_fileName.empty() || i_size == nullptr || i_mode == nullptr)
		return nullptr;

	*i_size = 0;
	FILE* file = fopen(i_fileName.c_str(), i_mode);
	if (file)
	{
		fseek(file, 0, SEEK_END);
		*i_size = ftell(file);
		fseek(file, 0, SEEK_SET);
		buffer = (unsigned char*)malloc(*i_size);
		*i_size = fread(buffer, sizeof(unsigned char), *i_size, file);
		fclose(file);
	}

	if (!buffer)
	{
		std::string message = "Get data from file(";
		message.append(i_fileName).append(") failed!");
		printf("%s", message.c_str());
	}
	return buffer;
}

/////////////// Strings ///////////////

std::vector<std::string> GameUtils::split(const std::string& i_str, const std::string& i_delim)
{
	std::vector<std::string> result;
	size_t length = i_str.length();
	size_t delimLength = i_delim.length();
	if (delimLength == 0)
		return result;

	size_t start = 0;
	while (start < length)
	{
		int end = i_str.find(i_delim, start);
		if (end == -1)
		{
			result.push_back(i_str.substr(start, length - start));
			return result;
		}
		result.push_back(i_str.substr(start, end - start));
		start = end + delimLength;
	}
	return result;
}
