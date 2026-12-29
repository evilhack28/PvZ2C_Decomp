//
//  GameLogic.h
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "InterfaceConfigView.h"
#include "InterfaceHand.h"
#include "XYGameData.h"

enum XYKeyCode
{
	XYKEY_BACK = 4,
	XYKEY_UP = 19,
	XYKEY_DOWN,
	XYKEY_LEFT,
	XYKEY_RIGHT,
	XYKEY_OK
};

enum XYKeyAction
{
	XYACTION_NONE = -1,
	XYACTION_DOWN,
	XYACTION_UP
};

enum XYDirectionType
{
	XYDIR_UP = 19,
	XYDIR_DOWN,
	XYDIR_LEFT,
	XYDIR_RIGHT
};

bool CheckKeyIsOk(int i_key);
bool CheckKeyIsDir(int i_key);
bool CheckKeyIsBack(int i_key);
XYDirectionType KeyCode2Dir(int i_key);
int XYDir2key(XYDirectionType i_dir);
int XYDir2ConfigDir(XYDirectionType i_dir);
XYKeyCode Num2XYKeyCode(int i_key);
XYKeyAction Num2XYKeyAction(int i_action);

class GameLogic
{
public:
	GameLogic();
	virtual ~GameLogic();

	static GameLogic* GetInstance();

	void InitDev(double i_winW, double i_winH, double i_screenW, double i_screenH);
	void InitHand(InterfaceHand* i_hand);
	void InitConfigView(InterfaceConfigView* i_configView);
	void SetGetDatasFunction(std::function<std::pair<std::string, std::vector<XYGameData*>>()> i_func);
	void SetSendMsgFunction(std::function<void(std::string&)> i_func);
	void SetTVOpt(bool i_isTVOpt);
	void Update();

	bool OnDirectionKey(XYDirectionType i_dir, XYKeyAction i_action);
	bool OnConfirmKey(XYKeyCode i_key, XYKeyAction i_action);
	bool OnBackKey(XYKeyCode i_key, XYKeyAction i_action);
	void OnOtherKey(int i_key, XYKeyAction i_action);
	bool OnDragDrop(int i_key, XYKeyAction i_action);
	bool OnCancelDrag();
	void OnDrag(XYGameData* i_data);
	void OnDrop(XYGameData* i_data);

	void UpdateTouchDatas(bool i_updateLast);
	void UpdateClose();
	void UpdateLastObj();
	void DoClearData();
	void AddDatas(const std::vector<XYGameData*>& i_datas, XYGameData* i_parent);
	XYGameData* AddTouchData(const XYGameData& i_data, XYGameData* i_parent);
	XYGameData* AddScrollData(const XYGameData& i_data, XYGameData* i_parent);
	void PrintDatas(const std::vector<XYGameData*>* i_datas);

	std::string GetLayerName();
	bool CheckLayerChanged();
	bool GetOpenRealUpdate();
	XYGameData* GetCurrentObj();
	void SetCurrentObj(XYGameData* i_data);
	XYGameData* GetCloseObj();
	void SetCloseObj(XYGameData* i_data);
	XYGameData* GetGuideObj();
	void SetGuideObj(XYGameData* i_data);
	XYGameData* GetDefaultObj();
	void SetDefaultObj(XYGameData* i_data);
	XYGameData* GetLastObj();
	void SetLastObj(XYGameData* i_data);
	XYGameData* GetDragObj();
	void SetDragObj(XYGameData* i_data);
	bool GetDragstate();
	void SetDragstate(bool i_state);
	std::vector<XYGameData*> GetDropObjs();
	std::vector<XYGameData*> GetDropObjs(const std::vector<XYGameData*>* i_datas);
	XYGameData* FindObjByID(std::string i_id, const std::vector<XYGameData*>* i_datas);

	bool CheckObjIsUnnecessary(XYGameData* i_data);
	bool CheckSameParent(XYGameData* i_data1, XYGameData* i_data2);
	bool CheckScrollSlide(XYGameData* i_data, XYDirectionType i_dir);
	bool VectorContain(const std::vector<int>& i_vector, int i_value);

	XYGameData* SeekDefaultObj();
	XYGameData* SeekNearestObj(std::pair<double, double> i_pos, XYDirectionType i_dir);
	XYGameData* SeekNomalObj(XYDirectionType i_dir, XYGameData* i_cur, const std::vector<XYGameData*>* i_datas, XYGameData* i_parent);
	XYGameData* SeekForceMoveObj(XYDirectionType i_dir, XYGameData* i_cur, const std::vector<XYGameData*>* i_datas);
	XYGameData* SeekSliderObj(XYDirectionType i_dir, XYGameData* i_cur);
	XYGameData* SeekScrollItemObj(XYDirectionType i_dir, XYGameData* i_cur);
	XYGameData* SeekScrollViewObj(XYDirectionType i_dir, XYGameData* i_cur);
	XYGameData* SeekNextMoveObj(XYDirectionType i_dir, XYKeyAction i_action);

	double Radian2Angle(double i_radian);
	double Angle2Radian(double i_angle);
	double CalcRadian(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to);
	double CalcAngle(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to);
	double CalcLineDist(const std::pair<double, double>& i_from, const std::pair<double, double>& i_to);
	double CalcDistance(XYDirectionType i_dir, double i_radian, double i_dist);
	double CalcDistance(XYDirectionType i_dir, const std::pair<double, double>& i_from, const std::pair<double, double>& i_to);

	void SetHandVisible(bool i_visible);
	std::pair<double, double> GetHandPosCenter();
	std::pair<double, double> GetHandPosLeftTop();
	void MoveHandTo(double i_x, double i_y);
	void MoveHandTo(std::pair<double, double> i_pos);
	void MoveHandTo(XYGameData* i_data);
	void MoveScroll(XYGameData* i_data, XYDirectionType i_dir, std::pair<double, double> i_size);
	void MoveFromTo(std::pair<double, double> i_from, std::pair<double, double> i_to);
	void TouchFromTo(std::pair<double, double> i_from, std::pair<double, double> i_to);

	void SendMsgTips(std::string i_showType, bool i_showTips, double i_x, double i_y, std::string i_localImage, bool i_isClick);
	void SendMsgExit();
	void SendMsgClick(double i_x, double i_y);
	void SendMsgClick(std::pair<double, double> i_pos);
	void SendMsgDown(double i_x, double i_y);
	void SendMsgDown(std::pair<double, double> i_pos);
	void SendMsgMove(double i_x, double i_y);
	void SendMsgMove(std::pair<double, double> i_pos);
	void SendMsgUp(double i_x, double i_y);
	void SendMsgUp(std::pair<double, double> i_pos);
	void ShowAndroidUI(int i_show);

	static GameLogic* mInstance;

private:
	std::function<std::pair<std::string, std::vector<XYGameData*>>()> mGetDatasFunction;
	std::function<void(std::string&)> mSendMsgFunction;
	int mTouchState;
	std::vector<XYGameData*>* mTouch;
	std::vector<XYGameData*>* mScroll;
	std::string mLayerName;
	std::string mLastLayerName;
	bool mOpenRealUpdate;
	int mCur;
	int mClose;
	int mGuide;
	int mDefault;
	int mDrag;
	std::vector<int> mLast;
	bool mDragstate;
	double mWinW;
	double mWinH;
	double mScreenW;
	double mScreenH;
	double mDev2ScreenX;
	double mDev2ScreenY;
	bool mIsTVOpt;
	InterfaceHand* mHand;
	InterfaceConfigView* mConfigView;
};
