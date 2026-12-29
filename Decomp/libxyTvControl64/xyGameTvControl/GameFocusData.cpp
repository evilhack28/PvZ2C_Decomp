//
//  GameFocusData.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "GameFocusData.h"

/////////////// Lifecycle ///////////////

GameFocusData* GameFocusData::create(std::string i_hashId, int i_dir, std::string i_targetHashId)
{
	return new GameFocusData(i_hashId, i_dir, i_targetHashId);
}

GameFocusData::GameFocusData(std::string i_hashId, int i_dir, std::string i_targetHashId)
{
	mHashId = i_hashId;
	mDir = i_dir;
	mTargetHashId = i_targetHashId;
	mType = 2;
	mDesc = "move";
	mX = 0.0f;
	mY = 0.0f;
}

GameFocusData* GameFocusData::create(int i_type, std::string i_hashId, std::string i_desc)
{
	return new GameFocusData(i_type, i_hashId, i_desc);
}

GameFocusData::GameFocusData(int i_type, std::string i_hashId, std::string i_desc)
{
	mHashId = i_hashId;
	mDir = -1;
	mTargetHashId = "0";
	mType = i_type;
	mDesc = i_desc;
	mX = 0.0f;
	mY = 0.0f;
}

GameFocusData* GameFocusData::create(int i_type, std::string i_hashId, std::string i_desc, float i_x, float i_y)
{
	return new GameFocusData(i_type, i_hashId, i_desc, i_x, i_y);
}

GameFocusData::GameFocusData(int i_type, std::string i_hashId, std::string i_desc, float i_x, float i_y)
{
	mHashId = i_hashId;
	mDir = -1;
	mTargetHashId = "0";
	mType = i_type;
	mDesc = i_desc;
	mX = i_x;
	mY = i_y;
}

GameFocusData::~GameFocusData()
{
}

bool GameFocusData::init()
{
	return true;
}
