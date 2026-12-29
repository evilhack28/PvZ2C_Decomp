//
//  GameFileParse.h
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#pragma once

#include <map>
#include <string>
#include <vector>

#include "GameFocusData.h"
#include "GameLogic.h"

struct Vec2
{
	float x;
	float y;
};

class GameFileParse
{
public:
	GameFileParse();
	~GameFileParse();

	static GameFileParse* getInstance();

	void setPackageName(std::string i_packageName);
	int getVersion();

	void loadConfigData();
	void loadConfigData1();
	std::string loadFile(const std::string& i_filePath);
	void readCoercePosData(std::string i_data);
	void readSpecialPosData(std::string i_data);
	void readGECData(std::string i_data);
	void saveSpecialPosData(std::string i_desc, int i_type, std::string i_hashId);
	void saveSpecialPosData(std::string i_desc, int i_type, std::string i_hashId, float i_x, float i_y);
	void saveCoercePosData(std::string i_desc, std::string i_hashId, int i_dir, std::string i_targetHashId);
	void doClearCoerce();
	void doClearSpecial();

	std::vector<GameFocusData*> getCoercePosArray();
	std::vector<std::string> getCloseNodes();
	std::vector<std::string> checkCoerceNode(const std::string& i_hashId, XYDirectionType i_dir);
	void addDefaultNode(std::string i_hashId);
	bool checkDefaultNode(std::string i_hashId);
	bool checkUnnecessaryNode(std::string i_hashId);
	bool checkCloseNode(std::string i_hashId);

	int getTABSize(bool i_isTABH);
	bool checkTABHNode(std::string i_hashId);
	bool checkTABVNode(std::string i_hashId);
	int checkTABHNode(std::string i_hashId, bool i_isNext);
	int checkTABVNode(std::string i_hashId, bool i_isNext);
	std::string checkNextTABNode(int i_index, bool i_isTABH);
	std::string checkPreTABNode(int i_index, bool i_isTABH);
	std::string checkNextTABNode(std::string i_hashId, bool i_isTABH);
	std::string checkPreTABNode(std::string i_hashId, bool i_isTABH);

	bool checkKeyBindNode(int i_key, std::string i_hashId);
	bool getKeyBindNode(int i_key, std::string i_hashId, Vec2* i_pos);

private:
	static GameFileParse* s_pGameFileParse;

	std::vector<GameFocusData*> _CoercePosArr;
	std::map<std::string, GameFocusData*> _IgnoreArr;
	std::map<std::string, GameFocusData*> _DefaultArr;
	std::map<std::string, GameFocusData*> _CloseArr;
	std::vector<GameFocusData*> _TABHArr;
	std::vector<GameFocusData*> _TABVArr;
	std::vector<GameFocusData*> _XArr;
	std::vector<GameFocusData*> _YArr;
	std::vector<GameFocusData*> _LTArr;
	std::vector<GameFocusData*> _RTArr;
	std::vector<GameFocusData*> _STARTArr;
	std::vector<GameFocusData*> _SELECTArr;
	std::string _packageName;
	int _version;
};
