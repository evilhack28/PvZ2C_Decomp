#pragma once

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Widget.h"
#include "SexyAppFramework/ButtonListener.h"
#include "SexyAppFramework/EditListener.h"
#include "SexyAppFramework/EditWidget.h"

#include "InterfaceConfigView.h"
#include "MyButtonWidget.h"

class GameConfigView : public Sexy::Widget, public Sexy::ButtonListener, public Sexy::EditListener, public InterfaceConfigView
{
public:
	enum
	{
		EDIT_DESC = 1,
		EDIT_HASH,
		EDIT_TARGET_HASH,
		BTN_SAVE,
		BTN_LOAD,
		BTN_IGNORE,
		BTN_DEFAULT,
		BTN_CLOSE,
		BTN_FORCEMOVE,
		BTN_UP,
		BTN_DOWN,
		BTN_LEFT,
		BTN_RIGHT,
		BTN_KEY_X,
		BTN_KEY_Y,
		BTN_KEY_START,
		BTN_KEY_SELECT,
		BTN_TAB_H,
		BTN_TAB_V,
		BTN_TIP = 21
	};

	GameConfigView();
	virtual ~GameConfigView();

	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager);
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager);
	virtual void Update();
	virtual void Draw(Sexy::Graphics* g);

	virtual void ButtonDepress(int theId);
	virtual void EditWidgetText(int theId, const SexyString& theString);

	virtual void SetCurrentHash(int i_hash);
	virtual bool GetConfigViewVisible();
	virtual void SetConfigViewVisible(bool i_visible);

private:
	bool AllowChar(int theId, char theChar);
	std::string GetCurrentHash();
	void ShowTip(SexyString i_tip);
	void ClickBtnDir(int i_id);
	void ClickBtnFunc(int i_id);
	void ClickBtnBindKeys(int i_id);
	void ClickBtnSave();
	void ClickBtnLoad();

	int m_currentHash;
	Sexy::MyButtonWidget* m_btnTip;
	Sexy::MyButtonWidget* m_btnIgnore;
	Sexy::MyButtonWidget* m_btnDefault;
	Sexy::MyButtonWidget* m_btnClose;
	Sexy::MyButtonWidget* m_btnForceMove;
	Sexy::MyButtonWidget* m_btnUp;
	Sexy::MyButtonWidget* m_btnDown;
	Sexy::MyButtonWidget* m_btnLeft;
	Sexy::MyButtonWidget* m_btnRight;
	Sexy::MyButtonWidget* m_btnSave;
	Sexy::MyButtonWidget* m_btnLoad;
	Sexy::EditWidget* m_editDesc;
	Sexy::EditWidget* m_editHash;
	Sexy::EditWidget* m_editTargetHash;
	int m_startX;
	int m_startY;
	int m_stepX;
	int m_stepY;
	int _confType = 0;
	int m_dir = 1;
	std::string mVersion;
};
