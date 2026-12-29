#pragma once

#include <deque>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

class KeyEventListener;
class MessageListener;

class Dispatch
{
public:
	Dispatch();
	~Dispatch();

	static Dispatch* GetInstance();

	bool AddKeyEventListener(KeyEventListener* i_listener);
	bool RemoveKeyEventListener(KeyEventListener* i_listener);
	bool RemoveKeyEventListener(int i_id);
	bool AddMessageListener(MessageListener* i_listener);
	bool RemoveMessageListener(MessageListener* i_listener);
	bool RemoveMessageListener(int i_id);

	void AddKeyEvent(int i_keyCode, int i_action);
	void AddMessage(std::string i_message);
	void Dispatching();
	void DispatchKeyEvent();
	void DispatchMessage();

private:
	static Dispatch* instance;

	std::vector<KeyEventListener*> mKeyListeners;
	std::deque<std::pair<int, int>*> mKeyEvents;
	std::mutex mKeyMutex;
	std::vector<MessageListener*> mMessageListeners;
	std::deque<std::string> mMessages;
	std::mutex mMessageMutex;
};
