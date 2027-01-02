//
//  GameHelper.h
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#pragma once

#include <stdarg.h>
#include <string>
#include <utility>
#include <vector>

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/Rect.h"

#include "XYGameData.h"

namespace Sexy
{
	class ButtonWidget;
	class ScrollWidget;
	class Widget;
	class WidgetContainer;
}

class Board;
class BoardEntity;
class BouncingArrow;
class CamelMinigameModule;
class DScrollView;
class DTransformNode;
class DVec2;
class Effect_BouncingArrow;
class GameMaskUI;
class MapEventItem;
class NostalgiaPVZGameView;
class PlantTrialViewUI;
class PVPHouseData;
class PVPMapUI;
class SeedChooser;
class UIWidget;
class UniverseMap;
class WorldMap;
class WorldMapCamera;

struct cJSON;

enum XYUIType
{
	XYUI_NOMAL,
	XYUI_CLOSE,
	XYUI_SCROLL,
	XYUI_SLIDER,
	XYUI_GUIDE,
	XYUI_GRID,
	XYUI_SEEDPACKET,
	XYUI_PLANTFOOD,
	XYUI_SHOVEL,
	XYUI_ARTIFACT,
	XYUI_SNAKE,
	XYUI_POOYAN,
	XYUI_AIRMISSILE
};

enum XYScrollType
{
	XYSCROLL_DISABLED,
	XYSCROLL_HORIZONTAL,
	XYSCROLL_VERTICAL,
	XYSCROLL_BOTH
};

class GameHelper
{
public:
	GameHelper();
	virtual ~GameHelper();

	static GameHelper* GetInstance();

	std::pair<std::string, std::vector<XYGameData*>> GetDatas();
	std::string GetLayerName();
	void SetTVOpt(bool i_isTVOpt);
	void Test();

	bool DoFindAllItem(Sexy::Graphics* g);
	bool DoFindAllWidget(Sexy::Widget* i_widget, Sexy::Graphics* g);
	bool DoFindAllWidget(Sexy::Widget* i_widget, int i_depth, Sexy::Graphics* g);
	bool DoFindAllNode(DTransformNode* i_node, Sexy::Graphics* g);
	bool DoFindDScrollView(DScrollView* i_scrollView, Sexy::Graphics* g);
	bool DoFindDScrollItem(DTransformNode* i_node, Sexy::Graphics* g);
	void DoFindScrollWidget(Sexy::ScrollWidget* i_widget, Sexy::Graphics* g);
	void DoFindWorldMap(WorldMap* i_worldMap, Sexy::Graphics* g);
	void DoFindUniverseMap(UniverseMap* i_universeMap, Sexy::Graphics* g);
	void DoFindPVPMapUI(PVPMapUI* i_mapUI, Sexy::Graphics* g);
	bool DoFindUIWidgets(Sexy::Graphics* g);
	bool DoFindUIWidgets(UIWidget* i_widget, Sexy::Graphics* g);
	void DoFindBoard(Board* i_board, Sexy::Graphics* g);
	bool DoFindBoardGuide(Board* i_board, Sexy::Graphics* g);
	bool DoFindArrowGuide(Sexy::Graphics* g);
	void DoFindSeedChooser(SeedChooser* i_seedChooser, Sexy::Graphics* g);
	void DoFindGameMaskUI(GameMaskUI* i_maskUI, Sexy::Graphics* g);
	void DoFindPlantTrialViewUI(PlantTrialViewUI* i_viewUI, Sexy::Graphics* g);
	void DoFindNostalgiaPVZGameViewUI(NostalgiaPVZGameView* i_view, Sexy::Graphics* g);
	void DoRemoveSettings(Sexy::Graphics* g);

	void DoClearData();
	void DoArrangeData();
	void DoArrangeXYGameDatas(std::vector<XYGameData*>* i_datas);
	void DoCopyData();

	void AddData(Sexy::Widget* i_widget, Sexy::Graphics* g);
	void AddData(UIWidget* i_widget, Sexy::Graphics* g);
	void AddData(DTransformNode* i_node, Sexy::Graphics* g);
	XYGameData* AddData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, XYUIType i_type, Sexy::Graphics* g, std::string i_name);
	XYGameData* AddData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, bool i_isClose, Sexy::Graphics* g, std::string i_name);
	XYGameData* AddGridData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, int i_plantType, Sexy::Graphics* g, std::string i_name);
	XYGameData* AddDataGuide(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, bool i_hide, Sexy::Graphics* g);
	XYGameData* AddDataScroll(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_containerRect, XYScrollType i_scrollType, Sexy::Graphics* g);
	XYGameData* AddDataSlider(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, float i_stepValue, bool i_horizontal, Sexy::Graphics* g);

	XYUIType CheckUIType(Sexy::Widget* i_widget);
	XYUIType CheckUIType(Sexy::WidgetContainer* i_widget);
	XYUIType CheckUIType(UIWidget* i_widget);
	XYUIType CheckUIType(DTransformNode* i_node);
	bool CheckScrollUI(Sexy::WidgetContainer* i_widget);
	bool CheckCloseUI(Sexy::Widget* i_widget);
	bool CheckCloseUI(UIWidget* i_widget);
	bool CheckCloseUI(DTransformNode* i_node);
	bool CheckMaskPanel(Sexy::Widget* i_widget);
	bool CheckMaskPanel(UIWidget* i_widget);
	bool CheckMaskPanel(DTransformNode* i_node);
	bool CheckUnnecessary(Sexy::Widget* i_widget);
	bool CheckUnnecessary(UIWidget* i_widget);
	bool CheckUnnecessary(DTransformNode* i_node);
	bool CheckContainHashId(std::string i_hashId);
	bool CheckButtonWidgetIsPVZ2UIButton(Sexy::ButtonWidget* i_button);
	std::vector<int> calcVirtualSize(void* i_object, int i_priority);

	bool CheckFullScreen(Sexy::Rect i_rect);
	bool CheckRectContains(Sexy::Rect i_parent, Sexy::Rect i_rect);
	bool CheckRectIn(Sexy::Rect i_parent, Sexy::Rect i_rect);
	bool CheckRectIn(std::vector<Sexy::Rect> i_parents, Sexy::Rect i_rect);
	bool CheckRectNeeded(Sexy::Rect i_rect);

	Sexy::Rect GetHitRect(Sexy::Widget* i_widget);
	Sexy::Rect GetHitRect(UIWidget* i_widget);
	Sexy::Rect GetHitRect(DTransformNode* i_node);
	Sexy::Rect GetHitRect(BoardEntity* i_entity, Board* i_board);
	Sexy::Rect GetFullScreenRect();
	Sexy::Rect GetCustomRect();
	Sexy::Rect GetLastRectParent();
	std::vector<Sexy::Rect> GetLastRectUncle();
	Sexy::Rect GetScrollRectByChildren(XYGameData* i_data);
	DVec2 GetScale(DTransformNode* i_node);
	Sexy::FPoint TransformWorldMapPointToScreen(WorldMapCamera* i_camera, Sexy::SexyVector2 i_origin, float i_x, float i_y);

	int CalcDepth(Sexy::WidgetContainer* i_widget);
	int CalcDepth(UIWidget* i_widget);
	int CalcDepth(DTransformNode* i_node);
	int FixInt(int i_value);
	int FixInt2(float i_value);

	std::string GetHashID(Sexy::WidgetContainer* i_widget);
	std::string GetHashID(UIWidget* i_widget);
	std::string GetHashID(DTransformNode* i_node);
	std::string GetHashID(Board* i_board, int i_col, int i_row);
	std::string GetHashID(BoardEntity* i_entity, int i_index);
	std::string GetHashID(BouncingArrow* i_arrow);
	std::string GetHashID(Effect_BouncingArrow* i_arrow);
	std::string GetHashID(CamelMinigameModule* i_module);
	std::string GetHashID(MapEventItem* i_item);
	std::string GetHashID(PVPHouseData* i_house, PVPMapUI* i_mapUI);
	std::string GetHashID(std::string i_str);
	int getHashCodeByString(const char* i_str);

	void DoDrawAll(Sexy::Graphics* g);
	void DoDrawByXYGameData(Sexy::Graphics* g, XYGameData* i_data);
	void DoDrawMouseTouchWidget(Sexy::Graphics* g);
	void DrawWidget(Sexy::Graphics* g, Sexy::Rect i_rect, std::string i_text, Sexy::Color i_color);

	std::string ToString();
	cJSON* ToJson();
	std::string& ReplaceAll(std::string& i_str, const std::string& i_old, const std::string& i_new);
	std::string& ReplaceAll2(std::string& i_str, const std::string& i_old, const std::string& i_new);

	void PrintLog(const char* i_format, ...);
	void PrintLog(int i_priority, const char* i_format, ...);
	void PrintLog(int i_priority, const char* i_tag, const char* i_format, va_list i_args);
	void PrintLogForever(const char* i_format, ...);
	void PrintLogForever(int i_priority, const char* i_format, ...);
	void PrintLog(Sexy::Widget* i_widget, int i_priority);
	void PrintLog(Sexy::WidgetContainer* i_widget, int i_priority);
	void PrintLog(UIWidget* i_widget, int i_priority);
	void PrintLog(DTransformNode* i_node, int i_priority);

	static GameHelper* msGameHelper;

	bool mShowLog;
	bool mIsTest;
	float mNodeScaleX;
	float mNodeScaleY;
	float mNodeOffsetX;
	float mNodeOffsetY;
	std::vector<XYGameData*> mDatas;
	std::vector<XYGameData*> mScrollDatas;
	std::vector<Sexy::Rect> mRectParents;
	std::vector<std::vector<Sexy::Rect>> mRectUncles;
	bool mIsConveyor;
	bool mIsPVP;
	bool mIsBoard;
	std::string mLayerName;
	bool mIsTVOpt;
	bool mHasStartGameButton;
};
