#pragma once

#include <functional>
#include <string>

class MessageListener
{
public:
	MessageListener();
	MessageListener(std::function<bool(const std::string&)> i_func);
	~MessageListener();

	int mId;
	int mFlag;
	std::function<bool(const std::string&)> mFunc;
};
