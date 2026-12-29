//
//  Dispatch.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "Dispatch.h"

#include "KeyEventListener.h"
#include "MessageListener.h"

Dispatch* Dispatch::instance = nullptr;

/////////////// Lifecycle ///////////////

Dispatch* Dispatch::GetInstance()
{
	if (instance == nullptr)
		instance = new Dispatch();
	return instance;
}

Dispatch::Dispatch()
{
}

Dispatch::~Dispatch()
{
	for (auto it = mKeyListeners.begin(); it != mKeyListeners.end(); ++it)
		delete *it;
	mKeyListeners.clear();
	mKeyEvents.clear();
	for (auto it = mMessageListeners.begin(); it != mMessageListeners.end(); ++it)
		delete *it;
	mMessageListeners.clear();
	mKeyEvents.clear();
}

/////////////// Listeners ///////////////

bool Dispatch::AddKeyEventListener(KeyEventListener* i_listener)
{
	if (i_listener == nullptr)
		return false;
	mKeyListeners.push_back(i_listener);
	return true;
}

bool Dispatch::RemoveKeyEventListener(KeyEventListener* i_listener)
{
	for (auto it = mKeyListeners.begin(); it != mKeyListeners.end(); ++it)
	{
		if (*it == i_listener)
		{
			mKeyListeners.erase(it);
			delete i_listener;
			return true;
		}
	}
	return false;
}

bool Dispatch::RemoveKeyEventListener(int i_id)
{
	for (auto it = mKeyListeners.begin(); it != mKeyListeners.end(); ++it)
	{
		KeyEventListener* listener = *it;
		if (listener->mId == i_id)
		{
			mKeyListeners.erase(it);
			delete listener;
			return true;
		}
	}
	return false;
}

bool Dispatch::AddMessageListener(MessageListener* i_listener)
{
	if (i_listener == nullptr)
		return false;
	mMessageListeners.push_back(i_listener);
	return true;
}

bool Dispatch::RemoveMessageListener(MessageListener* i_listener)
{
	for (auto it = mMessageListeners.begin(); it != mMessageListeners.end(); ++it)
	{
		if (*it == i_listener)
		{
			mMessageListeners.erase(it);
			delete i_listener;
			break;
		}
	}
	return true;
}

bool Dispatch::RemoveMessageListener(int i_id)
{
	for (auto it = mMessageListeners.begin(); it != mMessageListeners.end(); ++it)
	{
		MessageListener* listener = *it;
		if (listener->mId == i_id)
		{
			mMessageListeners.erase(it);
			delete listener;
			break;
		}
	}
	return true;
}

/////////////// Events ///////////////

void Dispatch::AddKeyEvent(int i_keyCode, int i_action)
{
	mKeyMutex.lock();
	mKeyEvents.push_back(new std::pair<int, int>(i_keyCode, i_action));
	mKeyMutex.unlock();
}

void Dispatch::AddMessage(std::string i_message)
{
	mMessageMutex.lock();
	mMessages.push_back(i_message);
	mMessageMutex.unlock();
}

void Dispatch::Dispatching()
{
	DispatchKeyEvent();
	DispatchMessage();
}

void Dispatch::DispatchKeyEvent()
{
	mKeyMutex.lock();
	if (mKeyEvents.empty())
	{
		mKeyMutex.unlock();
		return;
	}
	std::pair<int, int>* event = mKeyEvents.front();
	mKeyEvents.pop_front();
	mKeyMutex.unlock();

	int keyCode = event->first;
	int action = event->second;
	delete event;
	for (KeyEventListener* listener : mKeyListeners)
	{
		if (listener && listener->mFunc)
		{
			if (listener->mFunc(keyCode, action))
				return;
		}
	}
}

void Dispatch::DispatchMessage()
{
	mMessageMutex.lock();
	if (mMessages.empty())
	{
		mMessageMutex.unlock();
		return;
	}
	std::string message = mMessages.front();
	mMessages.pop_front();
	mMessageMutex.unlock();

	for (MessageListener* listener : mMessageListeners)
	{
		if (listener && listener->mFunc)
		{
			if (listener->mFunc(message))
				return;
		}
	}
}
