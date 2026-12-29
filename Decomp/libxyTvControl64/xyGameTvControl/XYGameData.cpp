//
//  XYGameData.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "XYGameData.h"

#include <sstream>

#include "../ThirdParty/cJSON/cJSON.h"

/////////////// Lifecycle ///////////////

XYGameData::XYGameData()
{
	mID = -1;
	mPID = 0;
	mType = 0;
	mPlantType = 0;
	mDragType = 0;
	mHide = false;
	mHorizontal = true;
	mStepValue = 0.8f;
	mScrollType = 0;
	mChildren = new std::vector<XYGameData*>();
	mScrollParent = nullptr;
}

XYGameData::XYGameData(int i_id, XYRect& i_rect)
{
	mID = i_id;
	mPID = 0;
	mType = 0;
	mPlantType = 0;
	mDrawRect = i_rect;
	mHitRect = i_rect;
	mDragType = 0;
	mHide = false;
	mHorizontal = true;
	mStepValue = 0.8f;
	mScrollType = 0;
	mChildren = new std::vector<XYGameData*>();
	mScrollParent = nullptr;
}

XYGameData::XYGameData(int i_id, XYRect& i_hitRect, XYRect& i_drawRect)
{
	mID = i_id;
	mPID = 0;
	mType = 0;
	mPlantType = 0;
	mDrawRect = i_drawRect;
	mHitRect = i_hitRect;
	mDragType = 0;
	mHide = false;
	mHorizontal = true;
	mStepValue = 0.8f;
	mScrollType = 0;
	mChildren = new std::vector<XYGameData*>();
	mScrollParent = nullptr;
}

XYGameData::XYGameData(const XYGameData& i_data)
{
	mID = i_data.mID;
	mPID = i_data.mPID;
	mType = i_data.mType;
	mDrawRect = i_data.mDrawRect;
	mHitRect = i_data.mHitRect;
	mPlantType = i_data.mPlantType;
	mDragType = i_data.mDragType;
	mHide = i_data.mHide;
	mHorizontal = i_data.mHorizontal;
	mStepValue = i_data.mStepValue;
	mScrollType = i_data.mScrollType;
	mContainerRect = i_data.mContainerRect;
	mChildren = nullptr;
	mScrollParent = nullptr;
}

XYGameData::~XYGameData()
{
	if (mChildren)
	{
		for (auto it = mChildren->begin(); it != mChildren->end(); ++it)
			delete *it;
		mChildren->clear();
		delete mChildren;
		mChildren = nullptr;
	}
	mScrollParent = nullptr;
}

bool XYGameData::operator==(const XYGameData& i_data)
{
	if (this == &i_data)
		return true;
	return mID == i_data.mID && mPID == i_data.mPID;
}

/////////////// Rects ///////////////

std::pair<double, double> XYGameData::GetRectCenter(const XYRect& i_rect)
{
	return std::pair<double, double>(i_rect.x + i_rect.width * 0.5, i_rect.y + i_rect.height * 0.5);
}

std::pair<double, double> XYGameData::GetHitRectCenter()
{
	return GetRectCenter(mHitRect);
}

std::pair<double, double> XYGameData::GetDrawRectCenter()
{
	return GetRectCenter(mDrawRect);
}

std::pair<double, double> XYGameData::GetRectSize(const XYRect& i_rect)
{
	return std::pair<double, double>(i_rect.width, i_rect.height);
}

std::pair<double, double> XYGameData::GetHitRectSize()
{
	return GetRectSize(mHitRect);
}

std::pair<double, double> XYGameData::GetDrawRectSize()
{
	return GetRectSize(mHitRect);
}

void XYGameData::SetScrollMargin(int i_left, int i_top, int i_right, int i_bottom)
{
}

/////////////// Serialization ///////////////

std::string XYGameData::ToString()
{
	cJSON* json = ToJson();
	char* text = cJSON_Print(json);
	std::string result(text);
	delete text;
	cJSON_Delete(json);
	return result;
}

std::string XYGameData::ToString2()
{
	std::string result;
	std::stringstream stream;
	stream << "mPID:" << mPID << ",mID:" << mID;
	stream >> result;
	stream.str();
	return result;
}

cJSON* XYGameData::ToJson()
{
	cJSON* json = cJSON_CreateObject();
	cJSON_AddNumberToObject(json, "ID", mID);
	cJSON_AddNumberToObject(json, "PID", mPID);
	cJSON_AddNumberToObject(json, "Type", mType);
	cJSON* hitRect = mHitRect.ToJson();
	cJSON* drawRect = mDrawRect.ToJson();
	cJSON_AddItemToObject(json, "HitRect", hitRect);
	cJSON_AddItemToObject(json, "DrawRect", drawRect);
	cJSON_AddNumberToObject(json, "DragType", mDragType);
	cJSON_AddNumberToObject(json, "ScrollParent", mScrollParent ? mScrollParent->mPID : 0);
	if (mType == 3)
	{
		cJSON_AddNumberToObject(json, "Horizontal", mHorizontal);
		cJSON_AddNumberToObject(json, "StepValue", mStepValue);
	}
	else if (mType == 2)
	{
		cJSON_AddNumberToObject(json, "ScrollType", mScrollType);
		cJSON_AddItemToObject(json, "ContainerRect", mContainerRect.ToJson());
		if (mChildren)
		{
			cJSON* children = cJSON_CreateArray();
			for (auto it = mChildren->begin(); it != mChildren->end(); ++it)
			{
				if (*it)
					cJSON_AddItemToArray(children, (*it)->ToJson());
			}
			cJSON_AddItemToObject(json, "Children", children);
		}
	}
	else if (mType == 4)
	{
		cJSON_AddNumberToObject(json, "Hide", mHide);
	}
	else if (mType == 5)
	{
		cJSON_AddNumberToObject(json, "PlantType", mPlantType);
	}
	return json;
}
