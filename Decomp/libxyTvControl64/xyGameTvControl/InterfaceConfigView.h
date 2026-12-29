#pragma once

class InterfaceConfigView
{
public:
	virtual ~InterfaceConfigView() = default;
	virtual void SetCurrentHash(int i_hash) = 0;
	virtual bool GetConfigViewVisible() = 0;
	virtual void SetConfigViewVisible(bool i_visible) = 0;
};
