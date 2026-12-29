//
//  GameConfigView.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "GameConfigView.h"

#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/WidgetManager.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/ScaledApp.h"
#include "PvZ/UIHelper.h"

#include "GameFileParse.h"
#include "GameHelper.h"

/////////////// Lifecycle ///////////////

GameConfigView::GameConfigView()
{
	m_currentHash = 0;
	m_btnTip = nullptr;
	m_btnIgnore = nullptr;
	m_btnDefault = nullptr;
	m_btnForceMove = nullptr;
	m_btnClose = nullptr;
	m_btnUp = nullptr;
	m_btnDown = nullptr;
	m_btnLeft = nullptr;
	m_btnRight = nullptr;
	m_btnSave = nullptr;
	m_btnLoad = nullptr;
	m_editDesc = nullptr;
	m_editHash = nullptr;
	m_editTargetHash = nullptr;
	m_startX = S(30);
	m_startY = S(150);
	m_stepX = S(60);
	m_stepY = S(40);
}

GameConfigView::~GameConfigView()
{
	delete m_btnTip;
	delete m_btnIgnore;
	delete m_btnDefault;
	delete m_btnForceMove;
	delete m_btnClose;
	delete m_btnUp;
	delete m_btnDown;
	delete m_btnLeft;
	delete m_btnRight;
	delete m_btnSave;
	delete m_btnLoad;
	delete m_editDesc;
	delete m_editHash;
	delete m_editTargetHash;
}

void GameConfigView::AddedToManager(Sexy::WidgetManager* theWidgetManager)
{
	Sexy::Widget::AddedToManager(theWidgetManager);

	int btnWidth = S(50);
	int btnHeight = S(30);
	int editWidth = S(200);

	m_editDesc = new Sexy::EditWidget(EDIT_DESC, this);
	m_editDesc->SetFont(FONT_EDIT_NAME_WIDGET);
	m_editDesc->mMaxChars = 31;
	m_editDesc->Resize(m_startX + m_stepX, m_startY, editWidth, btnHeight);
	AddWidget(m_editDesc);

	m_editHash = new Sexy::EditWidget(EDIT_HASH, this);
	m_editHash->SetFont(FONT_EDIT_NAME_WIDGET);
	m_editHash->mMaxChars = 15;
	m_editHash->Resize(m_startX + m_stepX, m_startY + m_stepY, editWidth, btnHeight);
	AddWidget(m_editHash);

	m_btnIgnore = new Sexy::MyButtonWidget(BTN_IGNORE, this);
	m_btnIgnore->Resize(m_startX + m_stepX, m_startY + m_stepY * 2, btnWidth, btnHeight);
	m_btnIgnore->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnIgnore->mLabel = L"忽略";
	AddWidget(m_btnIgnore);

	m_btnDefault = new Sexy::MyButtonWidget(BTN_DEFAULT, this);
	m_btnDefault->Resize(m_startX + m_stepX * 2, m_startY + m_stepY * 2, btnWidth, btnHeight);
	m_btnDefault->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnDefault->mLabel = L"默认";
	AddWidget(m_btnDefault);

	m_btnClose = new Sexy::MyButtonWidget(BTN_CLOSE, this);
	m_btnClose->Resize(m_startX + m_stepX * 3, m_startY + m_stepY * 2, btnWidth, btnHeight);
	m_btnClose->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnClose->mLabel = L"返回";
	AddWidget(m_btnClose);

	m_btnForceMove = new Sexy::MyButtonWidget(BTN_FORCEMOVE, this);
	m_btnForceMove->Resize(m_startX + m_stepX * 4, m_startY + m_stepY * 2, btnWidth, btnHeight);
	m_btnForceMove->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnForceMove->mLabel = L"移动";
	AddWidget(m_btnForceMove);

	m_editTargetHash = new Sexy::EditWidget(EDIT_TARGET_HASH, this);
	m_editTargetHash->SetFont(FONT_EDIT_NAME_WIDGET);
	m_editTargetHash->mMaxChars = 15;
	m_editTargetHash->Resize(m_startX + m_stepX, m_startY + m_stepY * 4, editWidth, btnHeight);
	AddWidget(m_editTargetHash);

	m_btnUp = new Sexy::MyButtonWidget(BTN_UP, this);
	m_btnUp->Resize(m_startX, m_startY + m_stepY * 5, btnWidth, btnHeight);
	m_btnUp->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnUp->mLabel = L"按上";
	AddWidget(m_btnUp);

	m_btnDown = new Sexy::MyButtonWidget(BTN_DOWN, this);
	m_btnDown->Resize(m_startX + m_stepX, m_startY + m_stepY * 5, btnWidth, btnHeight);
	m_btnDown->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnDown->mLabel = L"按下";
	AddWidget(m_btnDown);

	m_btnLeft = new Sexy::MyButtonWidget(BTN_LEFT, this);
	m_btnLeft->Resize(m_startX + m_stepX * 2, m_startY + m_stepY * 5, btnWidth, btnHeight);
	m_btnLeft->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnLeft->mLabel = L"按左";
	AddWidget(m_btnLeft);

	m_btnRight = new Sexy::MyButtonWidget(BTN_RIGHT, this);
	m_btnRight->Resize(m_startX + m_stepX * 3, m_startY + m_stepY * 5, btnWidth, btnHeight);
	m_btnRight->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnRight->mLabel = L"按右";
	AddWidget(m_btnRight);

	m_btnSave = new Sexy::MyButtonWidget(BTN_SAVE, this);
	m_btnSave->Resize(m_startX, m_startY + m_stepY * 6, btnWidth * 2, btnHeight * 2);
	m_btnSave->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnSave->mLabel = L"保存";
	AddWidget(m_btnSave);

	m_btnLoad = new Sexy::MyButtonWidget(BTN_LOAD, this);
	m_btnLoad->Resize(m_startX + m_stepX * 2, m_startY + m_stepY * 6, btnWidth * 2, btnHeight * 2);
	m_btnLoad->SetFont(DEBUG_TEXT_FONT_SMALL);
	m_btnLoad->mLabel = L"加载";
	AddWidget(m_btnLoad);

	m_btnTip = new Sexy::MyButtonWidget(BTN_TIP, this);
	m_btnTip->Resize(mWidth / 2, mHeight / 2, theWidgetManager->mWidth, theWidgetManager->mHeight);
	m_btnTip->SetFont(DEBUG_TEXT_FONT);
	m_btnTip->mLabel = L"TIP";
	m_btnTip->SetColor(Sexy::MyButtonWidget::COLOR_BKG, Sexy::Color(212, 212, 212, 128));
	m_btnTip->SetColor(Sexy::MyButtonWidget::COLOR_LABEL, Sexy::Color(255, 0, 0));
	m_btnTip->SetColor(Sexy::MyButtonWidget::COLOR_LABEL_HILITE, Sexy::Color(255, 0, 0));
	AddWidget(m_btnTip);
	m_btnTip->SetVisible(false);
}

void GameConfigView::RemovedFromManager(Sexy::WidgetManager* theWidgetManager)
{
	Sexy::Widget::RemovedFromManager(theWidgetManager);
}

/////////////// Update ///////////////

void GameConfigView::Update()
{
	Sexy::Widget::Update();
}

/////////////// Input ///////////////

void GameConfigView::ButtonDepress(int theId)
{
	if (theId == BTN_SAVE)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_SAVE\n");
		ClickBtnSave();
	}
	else if (theId == BTN_LOAD)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_LOAD\n");
		ClickBtnLoad();
	}
	else if (theId == BTN_IGNORE || theId == BTN_DEFAULT || theId == BTN_CLOSE || theId == BTN_FORCEMOVE)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_IGNORE|BTN_DEFAULT|BTN_CLOSE|BTN_FORCEMOVE\n");
		ClickBtnFunc(theId);
	}
	else if (theId == BTN_KEY_X || theId == BTN_KEY_Y || theId == BTN_KEY_START || theId == BTN_KEY_SELECT || theId == BTN_TAB_H || theId == BTN_TAB_V)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_KEY\n");
		ClickBtnBindKeys(theId);
	}
	else if (theId == BTN_UP || theId == BTN_DOWN || theId == BTN_LEFT || theId == BTN_RIGHT)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_UP|BTN_DOWN|BTN_LEFT|BTN_RIGHT\n");
		ClickBtnDir(theId);
	}
	else if (theId == BTN_TIP)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_TIP\n");
		m_btnTip->SetVisible(false);
	}
}

void GameConfigView::EditWidgetText(int theId, const SexyString& theString)
{
}

bool GameConfigView::AllowChar(int theId, char theChar)
{
	switch (theChar)
	{
	case '#':
	case '$':
	case '%':
	case '&':
	case '(':
	case ')':
	case '*':
	case '+':
	case '-':
	case '.':
	case ':':
	case '@':
	case '^':
		return false;
	default:
		return true;
	}
}

/////////////// Buttons ///////////////

void GameConfigView::ClickBtnDir(int i_id)
{
	if (i_id == BTN_UP)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_UP\n");
		m_dir = 3;
	}
	else if (i_id == BTN_DOWN)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_DOWN\n");
		m_dir = 4;
	}
	else if (i_id == BTN_LEFT)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_LEFT\n");
		m_dir = 1;
	}
	else if (i_id == BTN_RIGHT)
	{
		GameHelper::GetInstance()->PrintLog("EditWidgetText---BTN_RIGHT\n");
		m_dir = 2;
	}

	std::string hash = GetCurrentHash();
	if (!hash.empty())
	{
		SexyString text = Sexy::StringToSexyString(hash);
		m_editTargetHash->SetText(text);
	}
}

void GameConfigView::ClickBtnFunc(int i_id)
{
	if (i_id == BTN_IGNORE)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnFunc---BTN_IGNORE\n");
		_confType = 0;
	}
	else if (i_id == BTN_DEFAULT)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnFunc---BTN_DEFAULT\n");
		_confType = 1;
	}
	else if (i_id == BTN_CLOSE)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnFunc---BTN_CLOSE\n");
		_confType = -1002;
	}
	else if (i_id == BTN_FORCEMOVE)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnFunc---BTN_FORCEMOVE\n");
		_confType = 2;
	}

	std::string hash = GetCurrentHash();
	if (!hash.empty())
	{
		SexyString text = Sexy::StringToSexyString(hash);
		m_editHash->SetText(text);
	}
}

void GameConfigView::ClickBtnBindKeys(int i_id)
{
	if (i_id == BTN_KEY_X)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_KEY_X\n");
		_confType = 99;
	}
	else if (i_id == BTN_KEY_Y)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_KEY_Y\n");
		_confType = 100;
	}
	else if (i_id == BTN_KEY_START)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_KEY_START\n");
		_confType = 108;
	}
	else if (i_id == BTN_KEY_SELECT)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_KEY_SELECT\n");
		_confType = 109;
	}
	else if (i_id == BTN_TAB_H)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_TAB_H\n");
		_confType = 4;
	}
	else if (i_id == BTN_TAB_V)
	{
		GameHelper::GetInstance()->PrintLog("ClickBtnBindKeys---BTN_TAB_V\n");
		_confType = 5;
	}

	std::string hash = GetCurrentHash();
	if (!hash.empty())
	{
		SexyString text = Sexy::StringToSexyString(hash);
		m_editHash->SetText(text);
	}
}

void GameConfigView::ClickBtnSave()
{
	if (m_editDesc->mString.empty())
	{
		ShowTip(L"请输入备注!!!");
		return;
	}
	if (m_editHash->mString.empty())
	{
		ShowTip(L"请输入HashID!!!");
		return;
	}
	if (_confType == 2 && m_editTargetHash->mString.empty())
	{
		ShowTip(L"请输入MoveID!!!");
		return;
	}

	std::string desc = Sexy::SexyStringToUTF8String(m_editDesc->mString);
	std::string hash = Sexy::SexyStringToUTF8String(m_editHash->mString);
	if (_confType == 2)
	{
		std::string targetHash = Sexy::SexyStringToUTF8String(m_editTargetHash->mString);
		GameFileParse::getInstance()->saveCoercePosData(desc, hash, m_dir, targetHash);
	}
	else
	{
		GameHelper::GetInstance()->PrintLog("GameConfigView::ClickBtnSave---desc:%s, hash:%s, _confType:%d", desc.c_str(), hash.c_str(), _confType);
		GameFileParse::getInstance()->saveSpecialPosData(desc, _confType, hash, 0, 0);
	}
	m_editDesc->SetText(L"");
	m_editHash->SetText(L"");
	m_editTargetHash->SetText(L"");
	ShowTip(L"保存成功!!!");
}

void GameConfigView::ClickBtnLoad()
{
	GameFileParse::getInstance()->loadConfigData();
	ShowTip(L"加载成功!!!");
}

void GameConfigView::ShowTip(SexyString i_tip)
{
	m_btnTip->SetLable(i_tip);
	m_btnTip->SetVisible(true);
	GameHelper::GetInstance()->PrintLog("---GameConfigView::ShowTip---");
}

/////////////// Accessors ///////////////

std::string GameConfigView::GetCurrentHash()
{
	return std::to_string(m_currentHash);
}

void GameConfigView::SetCurrentHash(int i_hash)
{
	m_currentHash = i_hash;
}

bool GameConfigView::GetConfigViewVisible()
{
	return mVisible;
}

void GameConfigView::SetConfigViewVisible(bool i_visible)
{
	SetVisible(i_visible);
}

void GameConfigView::Draw(Sexy::Graphics* g)
{
	g->SetColor(Sexy::Color(0, 0, 0, 128));
	g->FillRect(0, 0, mWidth, mHeight);
	g->SetColor(Sexy::Color(255, 255, 255, 128));

	int labelWidth = S(60);
	int labelHeight = S(30);

	static Sexy::Rect versionLabelRect(m_startX, m_startY - m_stepY, labelWidth, labelHeight);
	SexyString versionLabel = L"版本:";
	WriteWordInRect(g, versionLabel, versionLabelRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);

	if (mVersion.empty())
	{
		GameFileParse::getInstance()->loadConfigData();
		int version = GameFileParse::getInstance()->getVersion();
		mVersion = std::to_string(version);
		GameHelper::GetInstance()->PrintLog("GameConfigView::Draw---mVersion:%d, %s", version, mVersion.c_str());
	}

	static Sexy::Rect versionRect(m_startX + m_stepX, m_startY - m_stepY, labelWidth, labelHeight);
	SexyString version = Sexy::StringToSexyString(mVersion);
	WriteWordInRect(g, version, versionRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);

	static Sexy::Rect descRect(m_startX, m_startY, labelWidth, labelHeight);
	SexyString descLabel = L"备注:";
	WriteWordInRect(g, descLabel, descRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);

	static Sexy::Rect hashRect(m_startX, m_startY + m_stepY, labelWidth, labelHeight);
	SexyString hashLabel = L"标识:";
	WriteWordInRect(g, hashLabel, hashRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);

	static Sexy::Rect funcRect(m_startX, m_startY + m_stepY * 2, labelWidth, labelHeight);
	SexyString funcLabel = L"功能:";
	WriteWordInRect(g, funcLabel, funcRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);

	static Sexy::Rect targetRect(m_startX, m_startY + m_stepY * 4, labelWidth, labelHeight);
	SexyString targetLabel = L"目标:";
	WriteWordInRect(g, targetLabel, targetRect, DEBUG_TEXT_FONT_SMALL, Sexy::Color::Red, DS_ALIGN_LEFT, false);
}
