//
//  GameHelper.h
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Graphics.h"

#include "XYGameData.h"

class GameHelper
{
public:
	static GameHelper* GetInstance();

	std::pair<std::string, std::vector<XYGameData*>> GetDatas();
	void DoDrawAll(Sexy::Graphics* g);
	void SetTVOpt(bool i_isTVOpt);
	void PrintLog(const char* i_format, ...);

	static GameHelper* msGameHelper;

	Sexy::Graphics* mGraphics;
	bool mShowLog;
};
