//
//  GameLogic.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "GameLogic.h"

#include <math.h>
#include <sstream>

#include "GameFileParse.h"
#include "YTS.h"

GameLogic* GameLogic::mInstance = nullptr;

/////////////// Keys ///////////////

int XYDir2ConfigDir(XYDirectionType i_dir)
{
	if (i_dir == XYDIR_UP)
		return 3;
	if (i_dir == XYDIR_DOWN)
		return 4;
	if (i_dir == XYDIR_LEFT)
		return 1;
	if (i_dir == XYDIR_RIGHT)
		return 2;
	return 0;
}

int XYDir2key(XYDirectionType i_dir)
{
	if (i_dir == XYDIR_UP)
		return XYKEY_UP;
	if (i_dir == XYDIR_DOWN)
		return XYKEY_DOWN;
	if (i_dir == XYDIR_LEFT)
		return XYKEY_LEFT;
	if (i_dir == XYDIR_RIGHT)
		return XYKEY_RIGHT;
	return 0;
}

XYDirectionType KeyCode2Dir(int i_key)
{
	if (i_key == XYKEY_UP)
		return XYDIR_UP;
	if (i_key == XYKEY_DOWN)
		return XYDIR_DOWN;
	if (i_key == XYKEY_LEFT)
		return XYDIR_LEFT;
	if (i_key == XYKEY_RIGHT)
		return XYDIR_RIGHT;
	return (XYDirectionType)0;
}

XYKeyAction Num2XYKeyAction(int i_action)
{
	if (i_action == 0)
		return XYACTION_DOWN;
	if (i_action == 1)
		return XYACTION_UP;
	return XYACTION_NONE;
}

bool CheckKeyIsBack(int i_key)
{
	return i_key == XYKEY_BACK || i_key == 97 || i_key == 111;
}

bool CheckKeyIsOk(int i_key)
{
	return i_key == XYKEY_OK || i_key == 66 || i_key == 96 || i_key == 763;
}

bool CheckKeyIsDir(int i_key)
{
	return i_key >= XYKEY_UP && i_key <= XYKEY_RIGHT;
}

XYKeyCode Num2XYKeyCode(int i_key)
{
	if (CheckKeyIsOk(i_key))
		return XYKEY_OK;
	if (CheckKeyIsBack(i_key))
		return XYKEY_BACK;
	if (CheckKeyIsDir(i_key))
	{
		if (i_key == XYKEY_UP)
			return XYKEY_UP;
		if (i_key == XYKEY_DOWN)
			return XYKEY_DOWN;
		if (i_key == XYKEY_LEFT)
			return XYKEY_LEFT;
		if (i_key == XYKEY_RIGHT)
			return XYKEY_RIGHT;
	}
	return (XYKeyCode)i_key;
}

/////////////// Lifecycle ///////////////

GameLogic* GameLogic::GetInstance()
{
	if (mInstance == nullptr)
		mInstance = new GameLogic();
	return mInstance;
}

GameLogic::GameLogic()
{
	mCur = 0;
	mClose = 0;
	mGuide = 0;
	mDefault = 0;
	mDrag = 0;
	mOpenRealUpdate = true;
	mTouchState = 1;
	mHand = nullptr;
	mConfigView = nullptr;
	mDragstate = false;
	mTouch = nullptr;
	mScroll = nullptr;
	mWinW = 1136;
	mWinH = 640;
	mScreenW = 1920;
	mScreenH = 1080;
	mDev2ScreenX = 1;
	mDev2ScreenY = 1;
	mIsTVOpt = true;
}

GameLogic::~GameLogic()
{
	DoClearData();
	mCur = 0;
	mClose = 0;
	mGuide = 0;
	mDefault = 0;
	mTouchState = 1;
	mDragstate = false;
	if (mTouch != nullptr)
	{
		for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
			delete *it;
		mTouch->clear();
		delete mTouch;
		mTouch = nullptr;
	}
	if (mScroll != nullptr)
	{
		for (auto it = mScroll->begin(); it != mScroll->end(); ++it)
			delete *it;
		mScroll->clear();
		delete mScroll;
		mScroll = nullptr;
	}
	mHand = nullptr;
	mConfigView = nullptr;
}

void GameLogic::InitDev(double i_winW, double i_winH, double i_screenW, double i_screenH)
{
	mWinW = i_winW;
	mWinH = i_winH;
	mScreenW = i_screenW;
	mScreenH = i_screenH;
	mDev2ScreenX = mScreenW / mWinW;
	mDev2ScreenY = mScreenH / mWinH;
	YTS::XYLOGI("GameLogic::InitDev---mWinW:%f, mWinH:%f, mScreenW:%f, mScreenH:%f, mDev2ScreenX:%f, mDev2ScreenY:%f", mWinW, mWinH, mScreenW, mScreenH, mDev2ScreenX, mDev2ScreenY);
}

void GameLogic::InitHand(InterfaceHand* i_hand)
{
	mHand = i_hand;
	YTS::XYLOGI("GameLogic::InitHand---hand:%p, mHand:%p", i_hand, mHand);
}

void GameLogic::InitConfigView(InterfaceConfigView* i_configView)
{
	mConfigView = i_configView;
}

void GameLogic::SetGetDatasFunction(std::function<std::pair<std::string, std::vector<XYGameData*>>()> i_func)
{
	mGetDatasFunction = i_func;
	YTS::XYLOGI("GameLogic::SetGetDatasFunction---");
}

void GameLogic::SetSendMsgFunction(std::function<void(std::string&)> i_func)
{
	mSendMsgFunction = i_func;
	YTS::XYLOGI("GameLogic::SetSendMsgFunction---");
}

void GameLogic::SetTVOpt(bool i_isTVOpt)
{
	mIsTVOpt = i_isTVOpt;
}

/////////////// Messages ///////////////

void GameLogic::SendMsgExit()
{
	std::string msg("rqexitui");
	if (mSendMsgFunction)
		mSendMsgFunction(msg);
}

void GameLogic::SendMsgClick(double i_x, double i_y)
{
	SendMsgDown(i_x, i_y);
	SendMsgUp(i_x, i_y);
}

void GameLogic::SendMsgClick(std::pair<double, double> i_pos)
{
	SendMsgClick(i_pos.first, i_pos.second);
}

void GameLogic::SendMsgDown(std::pair<double, double> i_pos)
{
	SendMsgDown(i_pos.first, i_pos.second);
}

void GameLogic::SendMsgMove(std::pair<double, double> i_pos)
{
	SendMsgMove(i_pos.first, i_pos.second);
}

void GameLogic::SendMsgUp(std::pair<double, double> i_pos)
{
	SendMsgUp(i_pos.first, i_pos.second);
}

void GameLogic::ShowAndroidUI(int i_show)
{
	std::stringstream ss;
	ss << i_show;
	std::string msg = "{";
	msg += "\"showAgreement\":";
	msg += ss.str();
	msg += "}";
	if (mSendMsgFunction)
		mSendMsgFunction(msg);
}

void GameLogic::SendMsgTips(std::string i_showType, bool i_showTips, double i_x, double i_y, std::string i_localImage, bool i_isClick)
{
	double x = i_x * mDev2ScreenX;
	double y = i_y * mDev2ScreenY;
	std::string posX;
	std::string posY;
	std::string showTips;
	std::string isClick;
	std::stringstream ssX;
	ssX << (int)x;
	ssX >> posX;
	std::stringstream ssY;
	ssY << (int)y;
	ssY >> posY;
	std::stringstream ssTips;
	ssTips << (int)i_showTips;
	ssTips >> showTips;
	std::stringstream ssClick;
	ssClick << (int)i_isClick;
	ssClick >> isClick;
	std::string msg = "{\"showType\":\"" + i_showType + "\",";
	msg += "\"showTips\":" + showTips + ",";
	msg += "\"showPosX\":" + posX + ",";
	msg += "\"showPosY\":" + posY + ",";
	if (!i_localImage.empty())
		msg += "\"localImage\":\"" + i_localImage + "\",";
	else
		msg += "\"localImage\":\"\",";
	msg += "\"isClick\":" + isClick;
	msg += "}";
	ssX.str("");
	ssY.str("");
	ssTips.str("");
	ssClick.str("");
	if (mSendMsgFunction)
		mSendMsgFunction(msg);
}

void GameLogic::SendMsgUp(double i_x, double i_y)
{
	double x = i_x * mDev2ScreenX;
	double y = i_y * mDev2ScreenY;
	std::string posX;
	std::string posY;
	std::stringstream ssX;
	ssX << x;
	ssX >> posX;
	std::stringstream ssY;
	ssY << y;
	ssY >> posY;
	std::string msg = "{\"jsonType\":\"touchEvent\",";
	msg += "\"action\":1,";
	msg += "\"x\":" + posX + ",";
	msg += "\"y\":" + posY;
	msg += "}";
	ssX.str("");
	ssY.str("");
	if (mTouchState == 0 || mTouchState == 2)
	{
		if (mSendMsgFunction)
			mSendMsgFunction(msg);
		mTouchState = 1;
	}
}

void GameLogic::SendMsgMove(double i_x, double i_y)
{
	double x = i_x * mDev2ScreenX;
	double y = i_y * mDev2ScreenY;
	std::string posX;
	std::string posY;
	std::stringstream ssX;
	ssX << x;
	ssX >> posX;
	std::stringstream ssY;
	ssY << y;
	ssY >> posY;
	std::string msg = "{\"jsonType\":\"touchEvent\",";
	msg += "\"action\":2,";
	msg += "\"x\":" + posX + ",";
	msg += "\"y\":" + posY;
	msg += "}";
	ssX.str("");
	ssY.str("");
	if (mTouchState == 0 || mTouchState == 2)
	{
		if (mSendMsgFunction)
			mSendMsgFunction(msg);
		mTouchState = 2;
	}
}

void GameLogic::SendMsgDown(double i_x, double i_y)
{
	double x = i_x * mDev2ScreenX;
	double y = i_y * mDev2ScreenY;
	std::string posX;
	std::string posY;
	std::stringstream ssX;
	ssX << x;
	ssX >> posX;
	std::stringstream ssY;
	ssY << y;
	ssY >> posY;
	std::string msg = "{\"jsonType\":\"touchEvent\",";
	msg += "\"action\":0,";
	msg += "\"x\":" + posX + ",";
	msg += "\"y\":" + posY;
	msg += "}";
	ssX.str("");
	ssY.str("");
	if (mTouchState == 1)
	{
		if (mSendMsgFunction)
			mSendMsgFunction(msg);
		mTouchState = 0;
	}
}

/////////////// Datas ///////////////

bool GameLogic::CheckLayerChanged()
{
	return mLastLayerName.compare(mLayerName) != 0;
}

std::string GameLogic::GetLayerName()
{
	return mLayerName;
}

XYGameData* GameLogic::AddTouchData(const XYGameData& i_data, XYGameData* i_parent)
{
	XYGameData* pData = new XYGameData(i_data);
	if (i_parent != nullptr)
		pData->mScrollParent = i_parent;
	if (mTouch == nullptr)
		mTouch = new std::vector<XYGameData*>();
	mTouch->push_back(pData);
	return pData;
}

XYGameData* GameLogic::AddScrollData(const XYGameData& i_data, XYGameData* i_parent)
{
	XYGameData* pData = new XYGameData(i_data);
	if (i_parent != nullptr)
		pData->mScrollParent = i_parent;
	if (mScroll == nullptr)
		mScroll = new std::vector<XYGameData*>();
	mScroll->push_back(pData);
	return pData;
}

void GameLogic::AddDatas(const std::vector<XYGameData*>& i_datas, XYGameData* i_parent)
{
	XYGameData* pScroll = nullptr;
	for (auto it = i_datas.begin(); it != i_datas.end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData == nullptr)
			continue;
		if (CheckObjIsUnnecessary(pData))
		{
			YTS::XYLOGI("GameLogic::AddDatas---CheckObjIsUnnecessary---pData:%d,%d", pData->mID, pData->mPID);
			continue;
		}
		if (pData->mType == 2)
		{
			if (pData->mChildren != nullptr && pData->mChildren->size() > 0)
			{
				if (i_parent != nullptr)
					AddTouchData(*pData, i_parent);
				pScroll = AddScrollData(*pData, i_parent);
			}
			else
			{
				AddTouchData(*pData, i_parent);
			}
		}
		else
		{
			XYGameData* pTouch = AddTouchData(*pData, i_parent);
			if (pData->mType == 1)
			{
				SetCloseObj(pTouch);
				YTS::XYLOGI("GameLogic::AddDatas---mClose:%d", mClose);
			}
			else if (pData->mType == 4)
			{
				SetGuideObj(pTouch);
				YTS::XYLOGI("GameLogic::AddDatas---mGuide:%d", mGuide);
			}
		}
		if (pData->mChildren != nullptr && pData->mChildren->size() > 0)
			AddDatas(*pData->mChildren, pScroll);
	}
}

void GameLogic::PrintDatas(const std::vector<XYGameData*>* i_datas)
{
	YTS::XYLOGI("GameLogic::PrintDatas---start");
	if (i_datas == nullptr)
		return;
	for (auto it = i_datas->begin(); it != i_datas->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData != nullptr)
			YTS::XYLOGI("addr:%p, 0x%x, %s", pData, pData, pData->ToString().c_str());
	}
	YTS::XYLOGI("GameLogic::PrintDatas---end");
}

void GameLogic::DoClearData()
{
	YTS::XYLOGI("GameLogic::DoClearData---");
	if (mTouch != nullptr)
	{
		for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
			delete *it;
		mTouch->clear();
		delete mTouch;
		mTouch = nullptr;
	}
	if (mScroll != nullptr)
	{
		for (auto it = mScroll->begin(); it != mScroll->end(); ++it)
			delete *it;
		mScroll->clear();
		delete mScroll;
		mScroll = nullptr;
	}
	mClose = 0;
	mGuide = 0;
	YTS::XYLOGI("GameLogic::DoClearData---end");
}

void GameLogic::UpdateTouchDatas(bool i_updateLast)
{
	SetHandVisible(true);
	std::pair<std::string, std::vector<XYGameData*>> datas;
	if (mGetDatasFunction)
	{
		datas = mGetDatasFunction();
		mLastLayerName = mLayerName;
		mLayerName = datas.first;
		YTS::XYLOGI("GameLogic::UpdateTouchDatas---datas.first:%s, datas.second:%d", datas.first.c_str(), datas.second.size());
	}
	DoClearData();
	AddDatas(datas.second, nullptr);
	UpdateClose();
	if (i_updateLast)
		UpdateLastObj();
	if (mOpenRealUpdate || GetCurrentObj() == nullptr)
	{
		XYGameData* pTarget = SeekDefaultObj();
		if (pTarget != nullptr)
		{
			YTS::XYLOGI("GameLogic::UpdateTouchDatas---pTarget:%s", pTarget->ToString().c_str());
			MoveHandTo(pTarget);
		}
	}
}

void GameLogic::UpdateLastObj()
{
	YTS::XYLOGI("GameLogic::UpdateLast---");
	if (mTouch == nullptr)
		return;
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData == nullptr)
			continue;
		for (auto itLast = mLast.begin(); itLast != mLast.end(); ++itLast)
		{
			if (pData->mPID == *itLast)
			{
				mLast.erase(itLast, mLast.end());
				YTS::XYLOGI("GameLogic::UpdateLast---end1");
				return;
			}
		}
	}
	YTS::XYLOGI("GameLogic::UpdateLast---end");
}

bool GameLogic::CheckObjIsUnnecessary(XYGameData* i_data)
{
	if (i_data == nullptr)
		return true;
	std::string id;
	std::stringstream ss;
	ss << i_data->mID;
	ss >> id;
	if (GameFileParse::getInstance()->checkUnnecessaryNode(id))
	{
		ss.str("");
		return true;
	}
	ss.str("");
	return false;
}

void GameLogic::UpdateClose()
{
	if (mTouch == nullptr)
		return;
	if (mClose != 0)
	{
		if (mLayerName.compare("Widget_Gonggao") == 0)
			SendMsgClick(GetCloseObj()->GetHitRectCenter());
		return;
	}
	int id = 0;
	std::stringstream ss;
	std::vector<std::string> closeNodes = GameFileParse::getInstance()->getCloseNodes();
	for (auto it = mTouch->begin(); it != mTouch->end(); it++)
	{
		XYGameData* pData = *it;
		if (pData == nullptr)
			continue;
		for (auto itNode = closeNodes.begin(); itNode != closeNodes.end(); itNode++)
		{
			std::string node = *itNode;
			ss << node;
			ss >> id;
			ss.clear();
			if (pData->mID == id)
			{
				SetCloseObj(pData);
				if (mLayerName.compare("Widget_Gonggao") == 0)
					SendMsgClick(pData->GetHitRectCenter());
				return;
			}
		}
	}
}

void GameLogic::Update()
{
	if (!mIsTVOpt)
		SetHandVisible(false);
	if (GetCurrentObj() != nullptr)
	{
		if (GetOpenRealUpdate())
			UpdateTouchDatas(false);
	}
	else
	{
		UpdateTouchDatas(false);
	}
}

/////////////// Hand ///////////////

std::pair<double, double> GameLogic::GetHandPosCenter()
{
	std::pair<double, double> pos;
	if (mHand != nullptr)
		pos = mHand->GetHandPosCenter();
	return pos;
}

std::pair<double, double> GameLogic::GetHandPosLeftTop()
{
	std::pair<double, double> pos;
	if (mHand != nullptr)
		pos = mHand->GetHandPosLeftTop();
	return pos;
}

void GameLogic::MoveHandTo(double i_x, double i_y)
{
	YTS::XYLOGI("GameLogic::MoveHandTo---pos:%f, %f", i_x, i_y);
	if (mHand != nullptr)
		mHand->MoveTo(i_x, i_y);
}

void GameLogic::MoveHandTo(std::pair<double, double> i_pos)
{
	MoveHandTo(i_pos.first, i_pos.second);
}

void GameLogic::MoveHandTo(XYGameData* i_data)
{
	if (i_data == nullptr)
		return;
	std::pair<double, double> center = i_data->GetDrawRectCenter();
	MoveHandTo(center.first, center.second);
	if (mConfigView != nullptr)
		mConfigView->SetCurrentHash(i_data->mID);
}

void GameLogic::SetHandVisible(bool i_visible)
{
	if (mHand == nullptr)
		return;
	if (mIsTVOpt)
		mHand->SetHandVisible(i_visible);
	else
		mHand->SetHandVisible(false);
}

/////////////// Key events ///////////////

bool GameLogic::OnBackKey(XYKeyCode i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::OnBackKey---key:%d, action:%d", i_key, i_action);
	if (i_action == XYACTION_UP)
	{
		if (mLayerName.compare("MainUI") == 0 || mLayerName.compare("LoginUI") == 0)
		{
			SendMsgExit();
			YTS::XYLOGI("GameLogic::OnBackKey---end---exit");
			return true;
		}
		XYGameData* pClose = GetCloseObj();
		if (pClose != nullptr)
		{
			std::pair<double, double> center = pClose->GetHitRectCenter();
			SendMsgClick(center.first, center.second);
			mOpenRealUpdate = true;
			YTS::XYLOGI("GameLogic::OnBackKey---end---close");
			return true;
		}
		std::pair<double, double> pos(mWinW - 2, mWinH - 2);
		SendMsgClick(pos.first, pos.second);
		YTS::XYLOGI("GameLogic::OnBackKey---end--close2");
		return true;
	}
	YTS::XYLOGI("GameLogic::OnBackKey---end");
	return false;
}

bool GameLogic::OnConfirmKey(XYKeyCode i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::OnConfirmKey---key:%d, action:%d", i_key, i_action);
	if (OnDragDrop(i_key, i_action))
		return true;
	if (i_action == XYACTION_UP)
	{
		YTS::XYLOGI("GameLogic::OnConfirmKey---1---key:%d, action:%d", i_key, i_action);
		std::pair<double, double> pos = GetHandPosLeftTop();
		XYGameData* pCur = GetCurrentObj();
		if (pCur != nullptr)
		{
			pos = pCur->GetHitRectCenter();
			SetLastObj(pCur);
			if (pCur->mID == 857085232)
			{
				ShowAndroidUI(1);
				return true;
			}
		}
		SendMsgClick(pos);
		mOpenRealUpdate = true;
		return true;
	}
	YTS::XYLOGI("GameLogic::OnConfirmKey---end");
	return true;
}

void GameLogic::OnOtherKey(int i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::OnOtherKey---key:%d, action:%d", i_key, i_action);
	switch (i_key)
	{
	case 7:
	case 144:
		if (mConfigView != nullptr)
		{
			bool visible = mConfigView->GetConfigViewVisible();
			mConfigView->SetConfigViewVisible(!visible);
		}
		break;
	}
}

bool GameLogic::OnDirectionKey(XYDirectionType i_dir, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::OnDirectionKey---dir:%d, action:%d", i_dir, i_action);
	if (!OnDragDrop(XYDir2key(i_dir), i_action))
		SeekNextMoveObj(i_dir, i_action);
	YTS::XYLOGI("GameLogic::OnDirectionKey---end");
	return true;
}

/////////////// Drag ///////////////

bool GameLogic::OnDragDrop(int i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::OnDragDrop---key:%d, action:%d", i_key, i_action);
	if (CheckKeyIsOk(i_key))
	{
		YTS::XYLOGI("GameLogic::OnDragDrop---OK");
		XYGameData* pCur = GetCurrentObj();
		if (pCur == nullptr)
		{
			YTS::XYLOGI("GameLogic::OnDragDrop---OK---!pCur");
			return false;
		}
		if (i_action == XYACTION_DOWN)
			return false;
		unsigned int type = pCur->mDragType;
		bool dragState = GetDragstate();
		YTS::XYLOGI("GameLogic::OnDragDrop---OK---dragState:%d, type:%d", dragState, type);
		if (type == 0)
			return false;
		if (type == 1)
		{
			if (dragState)
				OnDrop(pCur);
			else
				OnDrag(pCur);
		}
		else if (type == 2)
		{
			OnDrag(pCur);
		}
		else if (type == 3)
		{
			if (!mDragstate)
				return false;
			OnDrop(pCur);
		}
		YTS::XYLOGI("GameLogic::OnDragDrop---OK---end");
		return true;
	}
	if (CheckKeyIsDir(i_key))
	{
		YTS::XYLOGI("GameLogic::OnDragDrop---Dir");
		XYDirectionType dir = KeyCode2Dir(i_key);
		YTS::XYLOGI("GameLogic::OnDragDrop---Dir:%d", dir);
		mOpenRealUpdate = false;
		XYGameData* pCur = GetCurrentObj();
		if (pCur == nullptr)
		{
			YTS::XYLOGI("GameLogic::OnDragDrop---Dir:%d---!pCur", dir);
			return false;
		}
		if (i_action == XYACTION_UP)
			return false;
		bool dragState = GetDragstate();
		YTS::XYLOGI("GameLogic::OnDragDrop---Dir---dragState:%d", dragState);
		if (dragState)
		{
			std::vector<XYGameData*> drops = GetDropObjs(mTouch);
			if (drops.size() > 0)
			{
				YTS::XYLOGI("GameLogic::OnDragDrop---Dir---drops:%d", drops.size());
				XYGameData* pDrag = GetDragObj();
				if (pDrag != nullptr)
				{
					XYGameData* pTarget = SeekForceMoveObj(dir, pDrag, &drops);
					if (pTarget == nullptr)
						pTarget = SeekNomalObj(dir, pDrag, &drops, nullptr);
					if (pTarget != nullptr)
					{
						MoveFromTo(pDrag->GetHitRectCenter(), pTarget->GetHitRectCenter());
						SetDragObj(pTarget);
						SetCurrentObj(pTarget);
						MoveHandTo(pTarget);
					}
					return true;
				}
				return false;
			}
			SetDragstate(false);
			SendMsgUp(GetHandPosLeftTop());
			return true;
		}
		YTS::XYLOGI("GameLogic::OnDragDrop---Dir---end");
	}
	YTS::XYLOGI("GameLogic::OnDragDrop---end");
	return false;
}

void GameLogic::SetDragObj(XYGameData* i_data)
{
	mDrag = i_data == nullptr ? 0 : i_data->mPID;
}

void GameLogic::SetDragstate(bool i_state)
{
	mDragstate = i_state;
}

bool GameLogic::GetDragstate()
{
	return mDragstate;
}

std::vector<XYGameData*> GameLogic::GetDropObjs()
{
	return GetDropObjs(mTouch);
}

std::vector<XYGameData*> GameLogic::GetDropObjs(const std::vector<XYGameData*>* i_datas)
{
	std::vector<XYGameData*> drops;
	if (i_datas == nullptr)
		return drops;
	for (auto it = i_datas->begin(); it != i_datas->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData != nullptr && (pData->mDragType == 1 || pData->mDragType == 3))
			drops.push_back(pData);
	}
	return drops;
}

void GameLogic::OnDrop(XYGameData* i_data)
{
	SetDragstate(false);
	SetDragObj(nullptr);
	SendMsgUp(i_data->GetHitRectCenter());
}

void GameLogic::OnDrag(XYGameData* i_data)
{
	SetDragstate(true);
	SetDragObj(i_data);
	SendMsgDown(i_data->GetHitRectCenter());
}

void GameLogic::MoveScroll(XYGameData* i_data, XYDirectionType i_dir, std::pair<double, double> i_size)
{
	YTS::XYLOGI("GameLogic::MoveScroll---dir:%d, size:%f, %f", i_dir, i_size.first, i_size.second);
	std::pair<double, double> from = i_data->GetHitRectCenter();
	std::pair<double, double> to = from;
	switch (i_dir)
	{
	case XYDIR_UP:
		to.second += i_size.second;
		break;
	case XYDIR_DOWN:
		to.second -= i_size.second;
		break;
	case XYDIR_LEFT:
		to.first += i_size.first;
		break;
	case XYDIR_RIGHT:
		to.first -= i_size.first;
		break;
	}
	TouchFromTo(from, to);
}

void GameLogic::MoveFromTo(std::pair<double, double> i_from, std::pair<double, double> i_to)
{
	double x = i_to.first - i_from.first;
	double y = i_to.second - i_from.second;
	SendMsgMove(i_from.first + x * 0.25, i_from.second + y * 0.25);
	SendMsgMove(i_from.first + x * 0.5, i_from.second + y * 0.5);
	SendMsgMove(i_from.first + x * 0.75, i_from.second + y * 0.75);
	SendMsgMove(i_to);
}

void GameLogic::TouchFromTo(std::pair<double, double> i_from, std::pair<double, double> i_to)
{
	SendMsgDown(i_from);
	MoveFromTo(i_from, i_to);
	SendMsgUp(i_to);
}

bool GameLogic::OnCancelDrag()
{
	YTS::XYLOGI("GameLogic::OnCancelDrag---mDragstate:%d", mDragstate);
	if (mDragstate)
	{
		mDragstate = false;
		std::pair<double, double> pos = GetHandPosLeftTop();
		XYGameData* pDrag = GetDragObj();
		if (pDrag != nullptr)
		{
			pos = pDrag->GetHitRectCenter();
			SetCurrentObj(pDrag);
		}
		SendMsgUp(pos);
		YTS::XYLOGI("GameLogic::OnCancelDrag---end1");
		return true;
	}
	YTS::XYLOGI("GameLogic::OnCancelDrag---end");
	return false;
}

/////////////// Math ///////////////

double GameLogic::Radian2Angle(double i_radian)
{
	return i_radian * (180 / M_PI);
}

double GameLogic::Angle2Radian(double i_angle)
{
	return i_angle * (M_PI / 180);
}

double GameLogic::CalcRadian(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to)
{
	return atan2(i_from.second - i_to.second, i_to.first - i_from.first);
}

double GameLogic::CalcAngle(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to)
{
	return atan2(i_from.second - i_to.second, i_to.first - i_from.first) * (180 / M_PI);
}

double GameLogic::CalcLineDist(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to)
{
	double x = i_from.first - i_to.first;
	double y = i_from.second - i_to.second;
	return sqrt(x * x + y * y);
}

double GameLogic::CalcDistance(XYDirectionType i_dir, double i_radian, double i_dist)
{
	if (i_dist <= 1e-15f)
		return i_dist;
	double value = 1;
	if (i_dir == XYDIR_UP || i_dir == XYDIR_DOWN)
		value = fabs(sin(i_radian));
	else if (i_dir == XYDIR_LEFT || i_dir == XYDIR_RIGHT)
		value = fabs(cos(i_radian));
	if (value <= 1e-15f)
		value += 1e-15f;
	return i_dist / value;
}

double GameLogic::CalcDistance(XYDirectionType i_dir, const std::pair<double, double>& i_from, const std::pair<double, double>& i_to)
{
	double radian = CalcRadian(i_from, i_to);
	double dist = CalcLineDist(i_from, i_to);
	if (dist <= 1e-15f)
		return dist;
	double value = 1;
	if (i_dir == XYDIR_UP || i_dir == XYDIR_DOWN)
		value = fabs(sin(radian));
	else if (i_dir == XYDIR_LEFT || i_dir == XYDIR_RIGHT)
		value = fabs(cos(radian));
	if (value <= 1e-15f)
		value += 1e-15f;
	return dist / value;
}

/////////////// Objects ///////////////

XYGameData* GameLogic::FindObjByID(std::string i_id, const std::vector<XYGameData*>* i_datas)
{
	if (i_id.empty() || i_datas == nullptr)
		return nullptr;
	int id = 0;
	std::stringstream ss;
	ss << i_id;
	ss >> id;
	ss.str("");
	for (auto it = i_datas->begin(); it != i_datas->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData != nullptr)
		{
			if (pData->mID == id)
				return pData;
		}
	}
	return nullptr;
}

bool GameLogic::CheckSameParent(XYGameData* i_data1, XYGameData* i_data2)
{
	YTS::XYLOGI("GameLogic::CheckSameParent---");
	if (i_data1 == nullptr || i_data2 == nullptr)
	{
		YTS::XYLOGI("GameLogic::CheckSameParent---false");
		return false;
	}
	if (*i_data1 == *i_data2)
	{
		YTS::XYLOGI("GameLogic::CheckSameParent---true---1");
		return true;
	}
	XYGameData* pParent = i_data1->mScrollParent;
	while (pParent != nullptr)
	{
		if (*pParent == *i_data2)
		{
			YTS::XYLOGI("GameLogic::CheckSameParent---true---2");
			return true;
		}
		pParent = pParent->mScrollParent;
	}
	YTS::XYLOGI("GameLogic::CheckSameParent---end");
	return false;
}

bool GameLogic::CheckScrollSlide(XYGameData* i_data, XYDirectionType i_dir)
{
	YTS::XYLOGI("GameLogic::CheckScrollSlide---dir:%d", i_dir);
	if (i_data == nullptr || i_data->mType != 2)
		return true;
	unsigned int scrollType = i_data->mScrollType;
	YTS::XYLOGI("GameLogic::CheckScrollSlide---XYScrollType:%d", scrollType);
	if (scrollType == 0)
		return true;
	if (scrollType == 1)
	{
		if (i_dir != XYDIR_LEFT && i_dir != XYDIR_RIGHT)
			return true;
	}
	else if (scrollType == 2)
	{
		if (i_dir != XYDIR_UP && i_dir != XYDIR_DOWN)
			return true;
	}
	XYRect view = i_data->mHitRect;
	XYRect container = i_data->mContainerRect;
	YTS::XYLOGI("GameLogic::CheckScrollSlide---view:%d,%d,%d,%d", view.x, view.y, view.width, view.height);
	YTS::XYLOGI("GameLogic::CheckScrollSlide---container:%d,%d,%d,%d", container.x, container.y, container.width, container.height);
	if (i_dir == XYDIR_UP)
	{
		if (container.y < view.y)
			return false;
	}
	else if (i_dir == XYDIR_DOWN)
	{
		if (container.y + container.height > view.y + view.height)
			return false;
	}
	else if (i_dir == XYDIR_LEFT)
	{
		if (container.x < view.x)
			return false;
	}
	else if (i_dir == XYDIR_RIGHT)
	{
		if (container.x + container.width > view.x + view.width)
			return false;
	}
	YTS::XYLOGI("GameLogic::CheckScrollSlide---end");
	return true;
}

bool GameLogic::GetOpenRealUpdate()
{
	return mOpenRealUpdate;
}

void GameLogic::SetGuideObj(XYGameData* i_data)
{
	mGuide = i_data == nullptr ? 0 : i_data->mPID;
	YTS::XYLOGI("GameLogic::SetGuideObj---mGuide:%d", mGuide);
}

void GameLogic::SetCloseObj(XYGameData* i_data)
{
	mClose = i_data == nullptr ? 0 : i_data->mPID;
	YTS::XYLOGI("GameLogic::SetCloseObj---mClose:%d", mClose);
}

bool GameLogic::VectorContain(const std::vector<int>& i_vector, int i_value)
{
	for (std::vector<int>::const_iterator it = i_vector.begin(); it != i_vector.end(); ++it)
	{
		if (*it == i_value)
			return true;
	}
	return false;
}

void GameLogic::SetDefaultObj(XYGameData* i_data)
{
	mDefault = i_data == nullptr ? 0 : i_data->mPID;
	YTS::XYLOGI("GameLogic::SetDefaultObj---mDefault:%d", mDefault);
}

void GameLogic::SetLastObj(XYGameData* i_data)
{
	YTS::XYLOGI("GameLogic::SetLast---");
	if (i_data == nullptr)
	{
		YTS::XYLOGI("GameLogic::SetLast---pData == nullptr");
		return;
	}
	if (VectorContain(mLast, i_data->mPID))
		return;
	YTS::XYLOGI("GameLogic::SetLast---pid:%d", i_data->mPID);
	mLast.push_back(i_data->mPID);
}

void GameLogic::SetCurrentObj(XYGameData* i_data)
{
	mCur = i_data == nullptr ? 0 : i_data->mPID;
	YTS::XYLOGI("GameLogic::SetCurrent---mCur:%d", mCur);
}

XYGameData* GameLogic::GetCurrentObj()
{
	if (mCur == 0 || mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetCurrent---mCur:%d", mCur);
		return nullptr;
	}
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pTmp = *it;
		if (pTmp != nullptr)
		{
			if (pTmp->mPID == mCur)
			{
				YTS::XYLOGI("GameLogic::GetCurrent---pTmp:%s===addr:%p", pTmp->ToString2().c_str(), pTmp);
				return pTmp;
			}
		}
	}
	YTS::XYLOGI("GameLogic::GetCurrent---end---mCur:%d", mCur);
	return nullptr;
}

XYGameData* GameLogic::GetCloseObj()
{
	if (mClose == 0 || mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetCloseObj---mClose:%d", mClose);
		return nullptr;
	}
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pTmp = *it;
		if (pTmp != nullptr)
		{
			if (pTmp->mPID == mClose)
			{
				YTS::XYLOGI("GameLogic::GetCloseObj---pTmp:%s===addr:%p", pTmp->ToString2().c_str(), pTmp);
				return pTmp;
			}
		}
	}
	YTS::XYLOGI("GameLogic::GetCloseObj---end---mClose:%d", mClose);
	return nullptr;
}

XYGameData* GameLogic::GetGuideObj()
{
	if (mGuide == 0 || mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetGuideObj---mGuide:%d", mGuide);
		return nullptr;
	}
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pTmp = *it;
		if (pTmp != nullptr)
		{
			if (pTmp->mPID == mGuide)
			{
				YTS::XYLOGI("GameLogic::GetGuideObj---pTmp:%s===addr:%p", pTmp->ToString2().c_str(), pTmp);
				return pTmp;
			}
		}
	}
	YTS::XYLOGI("GameLogic::GetGuideObj---end---mGuide:%d", mGuide);
	return nullptr;
}

XYGameData* GameLogic::GetDragObj()
{
	if (mDrag == 0 || mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetDragObj---mDrag:%d", mDrag);
		return nullptr;
	}
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pTmp = *it;
		if (pTmp != nullptr)
		{
			if (pTmp->mPID == mDrag)
			{
				YTS::XYLOGI("GameLogic::GetDragObj---pTmp:%s===addr:%p", pTmp->ToString2().c_str(), pTmp);
				return pTmp;
			}
		}
	}
	YTS::XYLOGI("GameLogic::GetDragObj---end---mDrag:%d", mDrag);
	return nullptr;
}

XYGameData* GameLogic::GetLastObj()
{
	YTS::XYLOGI("GameLogic::GetLast---");
	if (mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetLast---mTouch == nullptr");
		return nullptr;
	}
	for (auto it = mLast.rbegin(); it != mLast.rend(); ++it)
	{
		int pid = *it;
		for (auto itTouch = mTouch->begin(); itTouch != mTouch->end(); ++itTouch)
		{
			XYGameData* pData = *itTouch;
			if (pData != nullptr)
			{
				if (pData->mPID == pid)
					return pData;
			}
		}
	}
	return nullptr;
}

XYGameData* GameLogic::GetDefaultObj()
{
	YTS::XYLOGI("GameLogic::GetDefaultObj---");
	if (mTouch == nullptr)
	{
		YTS::XYLOGI("GameLogic::GetDefaultObj---mTouch == nullptr");
		return nullptr;
	}
	std::stringstream ss;
	for (auto it = mTouch->begin(); it != mTouch->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData == nullptr)
			continue;
		if (mDefault != 0 && mDefault == pData->mPID)
		{
			YTS::XYLOGI("GameLogic::GetDefaultObj---mDefault:%d", mDefault);
			continue;
		}
		ss << pData->mID;
		std::string id;
		ss >> id;
		ss.clear();
		if (GameFileParse::getInstance()->checkDefaultNode(id))
		{
			ss.str("");
			return pData;
		}
	}
	ss.str("");
	YTS::XYLOGI("GameLogic::GetDefaultObj---end");
	return nullptr;
}

/////////////// Seek ///////////////

XYGameData* GameLogic::SeekDefaultObj()
{
	YTS::XYLOGI("GameLogic::SeekDefaultObj---");
	XYGameData* pGuide = GetGuideObj();
	if (pGuide != nullptr)
	{
		SetCurrentObj(pGuide);
		if (pGuide->mHide)
			SetHandVisible(false);
		else
			SetHandVisible(true);
		YTS::XYLOGI("GameLogic::SeekDefaultObj---Guide");
		return pGuide;
	}
	XYGameData* pCur = GetCurrentObj();
	if (pCur != nullptr)
	{
		SetCurrentObj(pCur);
		YTS::XYLOGI("GameLogic::SeekDefaultObj---Cur");
		return pCur;
	}
	XYGameData* pLast = GetLastObj();
	if (pLast != nullptr)
	{
		SetCurrentObj(pLast);
		SetDefaultObj(nullptr);
		YTS::XYLOGI("GameLogic::SeekDefaultObj---Last");
		return pLast;
	}
	XYGameData* pDefault = GetDefaultObj();
	if (pDefault != nullptr)
	{
		SetCurrentObj(pDefault);
		SetDefaultObj(pDefault);
		YTS::XYLOGI("GameLogic::SeekDefaultObj---Default");
		return pDefault;
	}
	if (mOpenRealUpdate)
	{
		SetCurrentObj(nullptr);
		YTS::XYLOGI("GameLogic::SeekDefaultObj---mOpenRealUpdate");
		return nullptr;
	}
	SetCurrentObj(nullptr);
	YTS::XYLOGI("GameLogic::SeekDefaultObj---end");
	return nullptr;
}

XYGameData* GameLogic::SeekNearestObj(std::pair<double, double> i_pos, XYDirectionType i_dir)
{
	YTS::XYLOGI("GameLogic::SeekNearestObj---pos:%f, %f", i_pos.first, i_pos.second);
	if (mTouch == nullptr)
		return nullptr;
	XYGameData* pTarget = nullptr;
	double minDist = -1;
	double limit = mWinW * 0.01;
	for (auto it = mTouch->begin(); it != mTouch->end(); it++)
	{
		XYGameData* pData = *it;
		if (pData == nullptr)
			continue;
		std::pair<double, double> center = pData->GetHitRectCenter();
		if (i_dir == XYDIR_UP)
		{
			if (center.second >= i_pos.second)
				continue;
		}
		else if (i_dir == XYDIR_DOWN)
		{
			if (center.second <= i_pos.second)
				continue;
		}
		else if (i_dir == XYDIR_LEFT)
		{
			if (center.first >= i_pos.first)
				continue;
		}
		else if (i_dir == XYDIR_RIGHT)
		{
			if (center.first <= i_pos.first)
				continue;
		}
		double dist = CalcLineDist(i_pos, center);
		if (dist < limit)
			continue;
		if (minDist == -1 || minDist > dist)
		{
			minDist = dist;
			pTarget = pData;
		}
	}
	return pTarget;
}

XYGameData* GameLogic::SeekForceMoveObj(XYDirectionType i_dir, XYGameData* i_cur, const std::vector<XYGameData*>* i_datas)
{
	YTS::XYLOGI("GameLogic::SeekForceMoveObj---");
	if (i_cur == nullptr || i_datas == nullptr)
		return nullptr;
	YTS::XYLOGI("GameLogic::SeekForceMoveObj---pCur---mID:%d, mPID:%d", i_cur->mID, i_cur->mPID);
	std::string id;
	std::stringstream ss;
	ss << i_cur->mID;
	ss >> id;
	ss.str("");
	std::vector<std::string> coercePosArr = GameFileParse::getInstance()->checkCoerceNode(id, i_dir);
	YTS::XYLOGI("GameLogic::SeekForceMoveObj---coercePosArr:%d", coercePosArr.size());
	XYGameData* pTarget = nullptr;
	for (auto it = coercePosArr.begin(); it != coercePosArr.end(); it++)
	{
		std::string targetId = *it;
		if (targetId.empty())
			continue;
		pTarget = FindObjByID(targetId, i_datas);
		if (pTarget != nullptr)
			break;
	}
	if (pTarget == nullptr)
		YTS::XYLOGI("GameLogic::SeekForceMoveObj---pTarget == nullptr");
	else
		YTS::XYLOGI("GameLogic::SeekForceMoveObj---pTarget---mID:%d, mPID:%d", pTarget->mID, pTarget->mPID);
	YTS::XYLOGI("GameLogic::SeekForceMoveObj---end");
	return pTarget;
}

XYGameData* GameLogic::SeekNomalObj(XYDirectionType i_dir, XYGameData* i_cur, const std::vector<XYGameData*>* i_datas, XYGameData* i_parent)
{
	YTS::XYLOGI("GameLogic::SeekNomalObj---");
	if (i_cur == nullptr || i_datas == nullptr)
		return nullptr;
	std::pair<double, double> curCenter = i_cur->GetHitRectCenter();
	std::pair<double, double> curSize = i_cur->GetHitRectSize();
	XYGameData* pTarget = nullptr;
	double minDist = -1;
	double radian = 1;
	double angle = 360;
	for (auto it = i_datas->begin(); it != i_datas->end(); ++it)
	{
		XYGameData* pData = *it;
		if (pData == nullptr || *pData == *i_cur)
			continue;
		if (i_parent != nullptr)
		{
			if (!CheckSameParent(pData, i_parent))
				continue;
		}
		std::pair<double, double> center = pData->GetHitRectCenter();
		if (i_dir == XYDIR_LEFT)
		{
			if (curCenter.first <= center.first)
				continue;
			radian = CalcRadian(curCenter, center);
			angle = Radian2Angle(radian);
			if (fabs(angle) <= 120)
				continue;
		}
		else if (i_dir == XYDIR_RIGHT)
		{
			if (curCenter.first >= center.first)
				continue;
			radian = CalcRadian(curCenter, center);
			angle = Radian2Angle(radian);
			if (fabs(angle) >= 60)
				continue;
		}
		else if (i_dir == XYDIR_UP)
		{
			if (curCenter.second <= center.second)
				continue;
			radian = CalcRadian(curCenter, center);
			angle = Radian2Angle(radian);
			if (fabs(angle) <= 30 || fabs(angle) >= 150)
				continue;
		}
		else if (i_dir == XYDIR_DOWN)
		{
			if (curCenter.second >= center.second)
				continue;
			radian = CalcRadian(curCenter, center);
			angle = Radian2Angle(radian);
			if (fabs(angle) <= 30 || fabs(angle) >= 150)
				continue;
		}
		double lineDis = CalcLineDist(curCenter, center);
		double dist = CalcDistance(i_dir, radian, lineDis);
		if (dist <= 10)
			continue;
		if (minDist == -1)
		{
			minDist = dist;
			pTarget = pData;
			YTS::XYLOGI("GameLogic::SeekNomalObj---0---pTarget---mID:%d, mPID:%d, fSqDist:%f, lineDis:%f, fDirAngle:%f", pData->mID, pData->mPID, dist, lineDis, angle);
		}
		else if (minDist > dist)
		{
			minDist = dist;
			pTarget = pData;
			YTS::XYLOGI("GameLogic::SeekNomalObj---1---pTarget---mID:%d, mPID:%d, fSqDist:%f, lineDis:%f, fDirAngle:%f", pData->mID, pData->mPID, dist, lineDis, angle);
		}
	}
	if (pTarget == nullptr)
		YTS::XYLOGI("GameLogic::SeekNomalObj---pTarget == nullptr");
	else
		YTS::XYLOGI("GameLogic::SeekNomalObj---pTarget---mID:%d, mPID:%d", pTarget->mID, pTarget->mPID);
	YTS::XYLOGI("GameLogic::SeekNomalObj---end");
	return pTarget;
}

XYGameData* GameLogic::SeekSliderObj(XYDirectionType i_dir, XYGameData* i_cur)
{
	YTS::XYLOGI("GameLogic::SeekSliderObj---");
	if (i_cur == nullptr || i_cur->mType != 3)
		return nullptr;
	std::pair<double, double> size = i_cur->GetHitRectSize();
	std::pair<double, double> from(i_cur->mHitRect.x, i_cur->mHitRect.y);
	double step = i_cur->mStepValue;
	YTS::XYLOGI("GameLogic::SeekSliderObj---mStepValue:%f", step);
	if (i_cur->mHorizontal)
	{
		if (i_dir == XYDIR_UP || i_dir == XYDIR_DOWN)
			return nullptr;
		from.first += size.first * 0.5;
		from.second += size.second * step;
	}
	else
	{
		if (i_dir == XYDIR_LEFT || i_dir == XYDIR_RIGHT)
			return nullptr;
		from.first += size.first * step;
		from.second += size.second * 0.5;
	}
	std::pair<double, double> to = from;
	double x = mWinW * 0.02;
	double y = mWinH * 0.02;
	switch (i_dir)
	{
	case XYDIR_UP:
		to.second += y;
		break;
	case XYDIR_DOWN:
		to.second -= y;
		break;
	case XYDIR_LEFT:
		to.first += x;
		break;
	case XYDIR_RIGHT:
		to.first -= x;
		break;
	}
	TouchFromTo(from, to);
	return nullptr;
}

XYGameData* GameLogic::SeekScrollItemObj(XYDirectionType i_dir, XYGameData* i_cur)
{
	YTS::XYLOGI("GameLogic::SeekScrollItemObj---");
	if (i_cur == nullptr)
		return nullptr;
	XYGameData* pScroll = i_cur->mScrollParent;
	if (pScroll == nullptr)
	{
		YTS::XYLOGI("GameLogic::SeekScrollItemObj---pScroll == nullptr");
		return nullptr;
	}
	if (CheckScrollSlide(pScroll, i_dir))
	{
		pScroll = pScroll->mScrollParent;
		if (pScroll == nullptr)
		{
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---CheckScrollSlide");
			return nullptr;
		}
		if (CheckScrollSlide(pScroll, i_dir))
		{
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---CheckScrollSlide---2");
			return nullptr;
		}
	}
	std::pair<double, double> scrollSize = pScroll->GetHitRectSize();
	std::pair<double, double> curSize = i_cur->GetHitRectSize();
	std::pair<double, double> scrollLeftDown(pScroll->mHitRect.x, pScroll->mHitRect.y + pScroll->mHitRect.height);
	std::pair<double, double> scrollRightUp(pScroll->mHitRect.x + pScroll->mHitRect.width, pScroll->mHitRect.y);
	std::pair<double, double> curLeftDown(i_cur->mHitRect.x, i_cur->mHitRect.y + i_cur->mHitRect.height);
	std::pair<double, double> curRightUp(i_cur->mHitRect.x + i_cur->mHitRect.width, i_cur->mHitRect.y);
	std::pair<double, double> halfSize(curSize.first * 0.5, curSize.second * 0.5);
	std::pair<double, double> moveSize(mWinW * (1.0 / 30), mWinH * (1.0 / 30));
	YTS::XYLOGI("GameLogic::SeekScrollItemObj---moveSize:%f, %f", moveSize.first, moveSize.second);
	switch (i_dir)
	{
	case XYDIR_UP:
		if (curRightUp.second - halfSize.second <= scrollRightUp.second)
		{
			MoveScroll(pScroll, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---Up");
			return i_cur;
		}
		break;
	case XYDIR_DOWN:
		if (curLeftDown.second + halfSize.second >= scrollLeftDown.second)
		{
			MoveScroll(pScroll, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---Down");
			return i_cur;
		}
		break;
	case XYDIR_LEFT:
		if (curLeftDown.first - halfSize.first <= scrollLeftDown.first)
		{
			MoveScroll(pScroll, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---Left");
			return i_cur;
		}
		break;
	case XYDIR_RIGHT:
		if (curRightUp.first + halfSize.first >= scrollRightUp.first)
		{
			MoveScroll(pScroll, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollItemObj---Right");
			return i_cur;
		}
		break;
	}
	XYGameData* pTarget = SeekNomalObj(i_dir, i_cur, mTouch, pScroll);
	if (pTarget != nullptr)
	{
		YTS::XYLOGI("GameLogic::SeekScrollItemObj---SeekNomalObj");
		return pTarget;
	}
	MoveScroll(pScroll, i_dir, moveSize);
	YTS::XYLOGI("GameLogic::SeekScrollItemObj---end");
	return i_cur;
}

XYGameData* GameLogic::SeekScrollViewObj(XYDirectionType i_dir, XYGameData* i_cur)
{
	YTS::XYLOGI("GameLogic::SeekScrollViewObj---");
	if (i_cur == nullptr || i_cur->mType != 2)
		return nullptr;
	if (i_cur->mScrollParent != nullptr)
		return nullptr;
	if (CheckScrollSlide(i_cur, i_dir))
	{
		YTS::XYLOGI("GameLogic::SeekScrollViewObj---CheckScrollSlide");
		return nullptr;
	}
	std::pair<double, double> viewLeftDown(i_cur->mHitRect.x, i_cur->mHitRect.y + i_cur->mHitRect.height);
	std::pair<double, double> viewRightUp(i_cur->mHitRect.x + i_cur->mHitRect.width, i_cur->mHitRect.y);
	std::pair<double, double> containerLeftDown(i_cur->mContainerRect.x, i_cur->mContainerRect.y + i_cur->mContainerRect.height);
	std::pair<double, double> containerRightUp(i_cur->mContainerRect.x + i_cur->mContainerRect.width, i_cur->mContainerRect.y);
	std::pair<double, double> moveSize(mWinW * (1.0 / 30), mWinH * (1.0 / 30));
	YTS::XYLOGI("GameLogic::SeekScrollViewObj---moveSize:%f, %f", moveSize.first, moveSize.second);
	switch (i_dir)
	{
	case XYDIR_UP:
		if (containerRightUp.second <= viewRightUp.second)
		{
			MoveScroll(i_cur, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollViewObj---Up");
			return i_cur;
		}
		break;
	case XYDIR_DOWN:
		if (containerLeftDown.second >= viewLeftDown.second)
		{
			MoveScroll(i_cur, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollViewObj---Down");
			return i_cur;
		}
		break;
	case XYDIR_LEFT:
		if (containerLeftDown.first <= viewLeftDown.first)
		{
			MoveScroll(i_cur, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollViewObj---Left");
			return i_cur;
		}
		break;
	case XYDIR_RIGHT:
		if (containerRightUp.first >= viewRightUp.first)
		{
			MoveScroll(i_cur, i_dir, moveSize);
			YTS::XYLOGI("GameLogic::SeekScrollViewObj---Right");
			return i_cur;
		}
		break;
	}
	return nullptr;
}

XYGameData* GameLogic::SeekNextMoveObj(XYDirectionType i_dir, XYKeyAction i_action)
{
	YTS::XYLOGI("GameLogic::SeekNextMoveObj---");
	if (i_action == XYACTION_UP)
	{
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---UP");
		return nullptr;
	}
	YTS::XYLOGI("GameLogic::SeekNextMoveObj---Down");
	UpdateTouchDatas(true);
	XYGameData* pCur = GetCurrentObj();
	if (pCur == nullptr)
	{
		std::pair<double, double> pos = GetHandPosLeftTop();
		XYGameData* pNearest = SeekNearestObj(pos, i_dir);
		if (pNearest != nullptr)
		{
			SetCurrentObj(pNearest);
			MoveHandTo(pNearest);
			YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekNearestObj");
			return pNearest;
		}
		if (mTouch == nullptr || mTouch->size() == 0)
		{
			double stepX = mWinW * 0.025;
			double stepY = mWinH * 0.05;
			if (i_dir == XYDIR_UP)
				pos.second -= stepY;
			else if (i_dir == XYDIR_DOWN)
				pos.second += stepY;
			else if (i_dir == XYDIR_LEFT)
				pos.first -= stepX;
			else if (i_dir == XYDIR_RIGHT)
				pos.first += stepX;
			double width = 10;
			double height = 10;
			if (mHand != nullptr)
			{
				std::pair<double, double> size = mHand->GetHandSize();
				width = size.first * 0.25;
				height = size.second * 0.25;
			}
			if (pos.first < 0)
				pos.first = 0;
			else if (pos.first > mWinW - width)
				pos.first = mWinW - width;
			if (pos.second < 0)
				pos.second = 0;
			else if (pos.second > mWinH - height)
				pos.second = mWinH - height;
			MoveHandTo(pos);
		}
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekNearestObj == nullptr");
		return nullptr;
	}
	XYGameData* pTarget = SeekSliderObj(i_dir, pCur);
	if (pTarget != nullptr)
	{
		SetCurrentObj(pTarget);
		MoveHandTo(pTarget);
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekSliderObj");
		return pTarget;
	}
	pTarget = SeekScrollViewObj(i_dir, pCur);
	if (pTarget != nullptr)
	{
		SetCurrentObj(pTarget);
		MoveHandTo(pTarget);
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekScrollViewObj");
		return pTarget;
	}
	pTarget = SeekScrollItemObj(i_dir, pCur);
	if (pTarget != nullptr)
	{
		SetCurrentObj(pTarget);
		MoveHandTo(pTarget);
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekScrollObj");
		return pTarget;
	}
	pTarget = SeekForceMoveObj(i_dir, pCur, mTouch);
	if (pTarget != nullptr)
	{
		SetCurrentObj(pTarget);
		MoveHandTo(pTarget);
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekForceMoveObj");
		return pTarget;
	}
	pTarget = SeekNomalObj(i_dir, pCur, mTouch, nullptr);
	if (pTarget != nullptr)
	{
		SetCurrentObj(pTarget);
		MoveHandTo(pTarget);
		YTS::XYLOGI("GameLogic::SeekNextMoveObj---SeekNomalObj");
		return pTarget;
	}
	YTS::XYLOGI("GameLogic::SeekNextMoveObj---end");
	return nullptr;
}
