#pragma once

#include <string>

class GameFocusData
{
public:
	GameFocusData(int i_type, std::string i_hashId, std::string i_desc);
	GameFocusData(int i_type, std::string i_hashId, std::string i_desc, float i_x, float i_y);
	GameFocusData(std::string i_hashId, int i_dir, std::string i_targetHashId);
	virtual ~GameFocusData();

	static GameFocusData* create(int i_type, std::string i_hashId, std::string i_desc);
	static GameFocusData* create(int i_type, std::string i_hashId, std::string i_desc, float i_x, float i_y);
	static GameFocusData* create(std::string i_hashId, int i_dir, std::string i_targetHashId);

	bool init();

	int mType;
	int mDir;
	std::string mDesc;
	std::string mHashId;
	std::string mTargetHashId;
	float mX;
	float mY;
};
