#pragma once

#include <functional>
#include <string>

class KeyEventListener
{
public:
	KeyEventListener();
	KeyEventListener(std::function<bool(int, int)> i_func);
	~KeyEventListener();

	int mId;
	int mFlag;
	std::function<bool(int, int)> mFunc;
};
