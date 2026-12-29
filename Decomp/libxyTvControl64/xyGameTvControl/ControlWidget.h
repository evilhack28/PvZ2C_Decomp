//
//  ControlWidget.h
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#pragma once

#include <bitset>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Widget.h"

#include "Dispatch.h"
#include "GameConfigView.h"
#include "GameLogic.h"
#include "HandWidget.h"
#include "XYGameData.h"

class PooyanShooter;
class SnakeNode;
class Zombie;

class ControlWidget : public Sexy::Widget
{
public:
	ControlWidget();
	virtual ~ControlWidget();

	virtual void Update();
	virtual void UpdateF(float theFrac);
	virtual void Draw(Sexy::Graphics* g);

	void Init();
	void Set(std::function<void(std::string&)> i_func);
	bool OnKeyEvent(int i_key, int i_action);
	bool OnMessageEvent(const std::string& i_message);

	Dispatch* mDispatch;
	bool mInited;

private:
	void InitWidgets();
	void InitGridData();

	void UpdateTimeScale();
	void UpdateSpecial();
	void AutoCollect();
	void DrawRecordNum(Sexy::Graphics* g);

	void OnDirection(XYDirectionType i_dir, XYKeyAction i_action);
	void OnOK(XYKeyCode i_key, XYKeyAction i_action);
	void OnBack(XYKeyCode i_key, XYKeyAction i_action);
	void OnOtherKey(int i_key, XYKeyAction i_action);
	bool OnDirectionSpecial(XYDirectionType i_dir, XYKeyAction i_action);
	bool OnOKSpecial(XYKeyCode i_key, XYKeyAction i_action);

	bool OnDragDrop(int i_key, XYKeyAction i_action);
	void OnDrag(XYGameData* i_data);
	void OnDrop(XYGameData* i_data);
	bool OnCancelDrag();
	XYGameData* GetDropPos();
	bool VectorContain(const std::vector<int>& i_vector, int i_value);

	void ShowTips();
	void ShowTips(std::string i_type, bool i_show, std::string i_image);
	void SendMsgTips(std::string i_type, bool i_show, double i_x, double i_y, std::string i_image, bool i_isClick);

	long mTick;
	unsigned long mStartTick;
	bool mIsTVOpt;
	std::string mPackageName;
	double mScaleX;
	double mScaleY;
	int mFlag;
	std::function<void(std::string&)> mSendMsgFunc;
	HandWidget* mHandWidget;
	GameConfigView* mConfigView;
	int mLastDropPID;
	std::pair<int, int> mGridSize;
	std::vector<XYGameData*> mGridDatas;
	XYGameData* mDraged;
	bool mIsBackPause;
	bool mIsSunBombOnClick;
	bool mIsCamelMinigame;
	SnakeNode* mSnake;
	std::map<int, int> mSnakeStates;
	bool mControl;
	PooyanShooter* mPooyanShooter;
	std::vector<Zombie*> mZombies;
	std::bitset<8> mTipsShown;
	long mTipsShowTime[8] = {};
	std::string mRecordNum;
	bool mIsDrawAll = false;
};
