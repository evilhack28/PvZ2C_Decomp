//
//  KeyEventListener.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "KeyEventListener.h"
#include "MessageListener.h"

static int sListenerId = 0;

/////////////// KeyEventListener ///////////////

KeyEventListener::KeyEventListener()
{
	mFlag = 0;
	mId = sListenerId++;
	mFunc = nullptr;
}

KeyEventListener::KeyEventListener(std::function<bool(int, int)> i_func)
{
	mFlag = 0;
	mId = sListenerId++;
	mFunc = i_func;
}

KeyEventListener::~KeyEventListener()
{
	mFunc = nullptr;
}

/////////////// MessageListener ///////////////

MessageListener::MessageListener()
{
	mFlag = 0;
	mId = sListenerId++;
	mFunc = nullptr;
}

MessageListener::MessageListener(std::function<bool(const std::string&)> i_func)
{
	mFlag = 0;
	mId = sListenerId++;
	mFunc = i_func;
}

MessageListener::~MessageListener()
{
	mFunc = nullptr;
}
