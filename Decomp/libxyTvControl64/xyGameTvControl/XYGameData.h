#pragma once

#include <string>
#include <utility>
#include <vector>

#include "XYRect.h"

struct cJSON;

class XYGameData
{
public:
	XYGameData();
	XYGameData(int i_id, XYRect& i_rect);
	XYGameData(int i_id, XYRect& i_hitRect, XYRect& i_drawRect);
	XYGameData(const XYGameData& i_data);
	~XYGameData();

	bool operator==(const XYGameData& i_data);

	std::pair<double, double> GetRectCenter(const XYRect& i_rect);
	std::pair<double, double> GetHitRectCenter();
	std::pair<double, double> GetDrawRectCenter();
	std::pair<double, double> GetRectSize(const XYRect& i_rect);
	std::pair<double, double> GetHitRectSize();
	std::pair<double, double> GetDrawRectSize();
	void SetScrollMargin(int i_left, int i_top, int i_right, int i_bottom);

	std::string ToString();
	std::string ToString2();
	cJSON* ToJson();

	int mID;
	int mPID;
	unsigned int mType;
	XYRect mDrawRect;
	XYRect mHitRect;
	unsigned int mDragType;
	int mPlantType;
	bool mHide;
	bool mHorizontal;
	float mStepValue;
	unsigned int mScrollType;
	XYRect mContainerRect;
	std::vector<XYGameData*>* mChildren;
	XYGameData* mScrollParent;
};
