//
//  GameFileParse.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "GameFileParse.h"

#include <cstdlib>
#include <fstream>

#include "../ThirdParty/cJSON/cJSON.h"

#include "GameHelper.h"
#include "GameUtils.h"

GameFileParse* GameFileParse::s_pGameFileParse = nullptr;

/////////////// Lifecycle ///////////////

GameFileParse* GameFileParse::getInstance()
{
	if (s_pGameFileParse == nullptr)
		s_pGameFileParse = new GameFileParse();
	return s_pGameFileParse;
}

GameFileParse::GameFileParse()
{
	GameHelper::GetInstance()->PrintLog("---GameFileParse::GameFileParse New---");
	std::string packageName = GameUtils::getPackageName();
	setPackageName(packageName);
	_version = 0;
}

GameFileParse::~GameFileParse()
{
	GameHelper::GetInstance()->PrintLog("---GameFileParse::~GameFileParse Del---");
	doClearCoerce();
	doClearSpecial();
}

/////////////// Accessors ///////////////

void GameFileParse::setPackageName(std::string i_packageName)
{
	_packageName = i_packageName;
	GameHelper::GetInstance()->PrintLog("---GameFileParse::setPackageName:%s---", i_packageName.c_str());
}

int GameFileParse::getVersion()
{
	return _version;
}

std::vector<GameFocusData*> GameFileParse::getCoercePosArray()
{
	return _CoercePosArr;
}

/////////////// Loading ///////////////

void GameFileParse::loadConfigData()
{
	std::string coerceData = "";
	std::string specialData = "";
	std::string gecData = "";
	std::string data = "";
	std::string path = GameUtils::getWritablePath();
	GameHelper::GetInstance()->PrintLog("---GameFileParse::loadConfigData:%s", path.c_str());

	data = getInstance()->loadFile(path + "coercePos.da");
	data = coerceData + data;
	getInstance()->readCoercePosData(data);

	data = getInstance()->loadFile(path + "specialPos.da");
	data = specialData + data;
	getInstance()->readSpecialPosData(data);

	data = getInstance()->loadFile(path + "gec.json");
	getInstance()->readGECData(data);
	GameHelper::GetInstance()->PrintLog("---GameFileParse::loadConfigData---");
}

void GameFileParse::loadConfigData1()
{
	std::string filePath = "";
	std::string data = "";

	filePath = "/data/data/" + _packageName + "/files/coercePos.da";
	data = getInstance()->loadFile(filePath);
	getInstance()->readCoercePosData(data);

	filePath = "/data/data/" + _packageName + "/files/specialPos.da";
	data = getInstance()->loadFile(filePath);
	getInstance()->readSpecialPosData(data);

	filePath = "/data/data/" + _packageName + "/files/gec.json";
	data = getInstance()->loadFile(filePath);
	getInstance()->readGECData(data);
	GameHelper::GetInstance()->PrintLog("---GameFileParse::loadConfigData1---");
}

std::string GameFileParse::loadFile(const std::string& i_filePath)
{
	GameHelper::GetInstance()->PrintLog("---GameFileParse::loadFile---filepath:(%s)---", i_filePath.c_str());
	unsigned long size;
	unsigned char* buffer = GameUtils::getFileData(i_filePath.c_str(), "r", &size);
	std::string data((char*)buffer, size);
	GameHelper::GetInstance()->PrintLog("---GameFileParse::loadFile---BufferData:(%s)---", data.c_str());
	delete[] buffer;
	return data;
}

void GameFileParse::readCoercePosData(std::string i_data)
{
	if (i_data == "")
		return;

	doClearCoerce();
	std::vector<std::string> data = GameUtils::split(i_data, ";");
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readCoercePosData---data:%d", data.size());
	for (size_t i = 0; i < data.size(); i++)
	{
		std::string item = data.at(i);
		std::vector<std::string> values = GameUtils::split(item, ",");
		if (values.size() < 4)
			continue;

		std::string hashId = values.at(1);
		std::string dirValue = values.at(2);
		int dir = atoi(dirValue.c_str());
		std::string targetHashId = values.at(3);
		GameFocusData* focusData = GameFocusData::create(hashId, dir, targetHashId);
		_CoercePosArr.push_back(focusData);
	}
}

void GameFileParse::readSpecialPosData(std::string i_data)
{
	if (i_data == "")
		return;

	doClearSpecial();
	std::vector<std::string> data = GameUtils::split(i_data, ";");
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---data:%d", data.size());
	for (size_t i = 0; i < data.size(); i++)
	{
		std::string item = data.at(i);
		std::vector<std::string> values = GameUtils::split(item, ",");
		if (values.size() < 3)
			continue;

		std::string typeValue = values.at(1);
		int type = atoi(typeValue.c_str());
		std::string hashId = values.at(2);
		double x = 0.0;
		double y = 0.0;
		if (values.size() > 4)
		{
			std::string xValue = values.at(3);
			std::string yValue = values.at(4);
			x = atof(xValue.c_str());
			y = atof(yValue.c_str());
		}

		GameFocusData* focusData = GameFocusData::create(type, hashId, "xy_test", x, y);
		if (type == 4)
			_TABHArr.push_back(focusData);
		else if (type == 5)
			_TABVArr.push_back(focusData);
		else if (type == 99)
			_XArr.push_back(focusData);
		else if (type == 100)
			_YArr.push_back(focusData);
		else if (type == 104)
			_LTArr.push_back(focusData);
		else if (type == 105)
			_RTArr.push_back(focusData);
		else if (type == 108)
			_STARTArr.push_back(focusData);
		else if (type == 109)
			_SELECTArr.push_back(focusData);
		else if (type == 0)
			_IgnoreArr[hashId] = focusData;
		else if (type == 1)
			_DefaultArr[hashId] = focusData;
		else if (type == -1002)
			_CloseArr[hashId] = focusData;
	}

	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_IgnoreArr:%d", _IgnoreArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_DefaultArr:%d", _DefaultArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_CloseArr:%d", _CloseArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_TABHArr:%d", _TABHArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_TABVArr:%d", _TABVArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_XArr:%d", _XArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_YArr:%d", _YArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_LTArr:%d", _LTArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_RTArr:%d", _RTArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_STARTArr:%d", _STARTArr.size());
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readSpecialPosData---_SELECTArr:%d", _SELECTArr.size());
}

void GameFileParse::readGECData(std::string i_data)
{
	GameHelper::GetInstance()->PrintLog("---GameFileParse::readGECData:data(%s)---", i_data.c_str());
	cJSON* json = cJSON_Parse(i_data.c_str());
	if (cJSON_HasObjectItem(json, "version"))
	{
		_version = cJSON_GetObjectItem(json, "version")->valueint;
		GameHelper::GetInstance()->PrintLog("---GameFileParse::readGECData:(%d)----", _version);
	}
	cJSON_Delete(json);
}

/////////////// Saving ///////////////

void GameFileParse::saveSpecialPosData(std::string i_desc, int i_type, std::string i_hashId)
{
	std::ofstream ofs;
	std::string filePath = "/data/data/" + _packageName + "/files/specialPos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveSpecialPosData---coercePos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_type << "," << i_hashId.c_str() << ";" << "\n";
	ofs << "\n";
	ofs.close();

	filePath = "/sdcard/" + _packageName + "_specialPos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveSpecialPosData---coercePos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_type << "," << i_hashId.c_str() << ";" << "\n";
	ofs << "\n";
	ofs.close();
}

void GameFileParse::saveSpecialPosData(std::string i_desc, int i_type, std::string i_hashId, float i_x, float i_y)
{
	std::ofstream ofs;
	std::string filePath = "/data/data/" + _packageName + "/files/specialPos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveSpecialPosData2---specialPos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_type << "," << i_hashId.c_str() << "," << i_x << "," << i_y << ";" << "\n";
	ofs << "\n";
	ofs.close();

	filePath = "/sdcard/" + _packageName + "_specialPos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveSpecialPosData2---specialPos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_type << "," << i_hashId.c_str() << "," << i_x << "," << i_y << ";" << "\n";
	ofs << "\n";
	ofs.close();
}

void GameFileParse::saveCoercePosData(std::string i_desc, std::string i_hashId, int i_dir, std::string i_targetHashId)
{
	std::ofstream ofs;
	std::string filePath = "/data/data/" + _packageName + "/files/coercePos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveCoercePosData---coercePos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_hashId.c_str() << "," << i_dir << "," << i_targetHashId.c_str() << ";" << "\n";
	ofs << "\n";
	ofs.close();

	filePath = "/sdcard/" + _packageName + "_coercePos.da";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::saveCoercePosData---coercePos:%s---", filePath.c_str());
	ofs.open(filePath.c_str(), std::ios::app);
	ofs << std::fixed;
	ofs << i_desc.c_str() << "," << i_hashId.c_str() << "," << i_dir << "," << i_targetHashId.c_str() << ";" << "\n";
	ofs << "\n";
	ofs.close();
}

/////////////// Clearing ///////////////

void GameFileParse::doClearCoerce()
{
	for (auto it = _CoercePosArr.begin(); it != _CoercePosArr.end(); it++)
		delete *it;
	_CoercePosArr.clear();
}

void GameFileParse::doClearSpecial()
{
	for (auto it = _IgnoreArr.begin(); it != _IgnoreArr.end(); it++)
		delete it->second;
	_IgnoreArr.clear();

	for (auto it = _DefaultArr.begin(); it != _DefaultArr.end(); it++)
		delete it->second;
	_DefaultArr.clear();

	for (auto it = _CloseArr.begin(); it != _CloseArr.end(); it++)
		delete it->second;
	_CloseArr.clear();

	for (auto it = _TABHArr.begin(); it != _TABHArr.end(); it++)
		delete *it;
	_TABHArr.clear();

	for (auto it = _TABVArr.begin(); it != _TABVArr.end(); it++)
		delete *it;
	_TABVArr.clear();

	for (auto it = _XArr.begin(); it != _XArr.end(); it++)
		delete *it;
	_XArr.clear();

	for (auto it = _YArr.begin(); it != _YArr.end(); it++)
		delete *it;
	_YArr.clear();

	for (auto it = _LTArr.begin(); it != _LTArr.end(); it++)
		delete *it;
	_LTArr.clear();

	for (auto it = _RTArr.begin(); it != _RTArr.end(); it++)
		delete *it;
	_RTArr.clear();

	for (auto it = _STARTArr.begin(); it != _STARTArr.end(); it++)
		delete *it;
	_STARTArr.clear();

	for (auto it = _SELECTArr.begin(); it != _SELECTArr.end(); it++)
		delete *it;
	_SELECTArr.clear();
}

/////////////// Nodes ///////////////

std::vector<std::string> GameFileParse::getCloseNodes()
{
	std::vector<std::string> ret;
	for (auto it = _CloseArr.rbegin(); it != _CloseArr.rend(); it++)
	{
		std::string hashId = it->first;
		GameFocusData* focusData = it->second;
		if (focusData && focusData->mType == -1002)
			ret.push_back(hashId);
	}
	return ret;
}

std::vector<std::string> GameFileParse::checkCoerceNode(const std::string& i_hashId, XYDirectionType i_dir)
{
	int dir = XYDir2ConfigDir(i_dir);
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkCoerceNode---hashId:%s, dirXY:%d, dir:%d", i_hashId.c_str(), i_dir, dir);
	std::vector<std::string> ret;
	if (_CoercePosArr.size() == 0)
		return ret;

	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkCoerceNode---_CoercePosArr:%d", _CoercePosArr.size());
	for (auto it = _CoercePosArr.rbegin(); it != _CoercePosArr.rend(); it++)
	{
		GameFocusData* focusData = *it;
		if (focusData == nullptr)
			continue;

		int focusDir = focusData->mDir;
		std::string hashId = focusData->mHashId;
		std::string targetHashId = focusData->mTargetHashId;
		if (focusDir != dir)
			continue;
		if (hashId.compare(i_hashId.c_str()) == 0)
			ret.push_back(targetHashId);
	}
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkCoerceNode---ret:%d", ret.size());
	return ret;
}

void GameFileParse::addDefaultNode(std::string i_hashId)
{
	GameFocusData* focusData = GameFocusData::create(1, i_hashId, "xy_test");
	_DefaultArr[i_hashId] = focusData;
}

bool GameFileParse::checkDefaultNode(std::string i_hashId)
{
	GameFocusData* pSpecialData = _DefaultArr[i_hashId];
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkDefaultNode---hashId:%s, pSpecialData:%p", i_hashId.c_str(), pSpecialData);
	if (pSpecialData)
		return pSpecialData->mType == 1;
	return false;
}

bool GameFileParse::checkUnnecessaryNode(std::string i_hashId)
{
	GameFocusData* focusData = _IgnoreArr[i_hashId];
	if (focusData)
		return focusData->mType == 0;
	return false;
}

bool GameFileParse::checkCloseNode(std::string i_hashId)
{
	GameFocusData* focusData = _CloseArr[i_hashId];
	if (focusData)
		return focusData->mType == -1002;
	return false;
}

/////////////// TAB nodes ///////////////

int GameFileParse::getTABSize(bool i_isTABH)
{
	if (i_isTABH)
		return _TABHArr.size();
	return _TABVArr.size();
}

bool GameFileParse::checkTABHNode(std::string i_hashId)
{
	std::vector<GameFocusData*> tabArr = _TABHArr;
	for (auto it = tabArr.begin(); it != tabArr.end(); it++)
	{
		GameFocusData* focusData = *it;
		if (focusData)
		{
			if (focusData->mHashId == i_hashId)
				return true;
		}
	}
	return false;
}

bool GameFileParse::checkTABVNode(std::string i_hashId)
{
	std::vector<GameFocusData*> tabArr = _TABVArr;
	for (auto it = tabArr.begin(); it != tabArr.end(); it++)
	{
		GameFocusData* focusData = *it;
		if (focusData)
		{
			if (focusData->mHashId == i_hashId)
				return true;
		}
	}
	return false;
}

int GameFileParse::checkTABHNode(std::string i_hashId, bool i_isNext)
{
	std::vector<GameFocusData*> tabArr = _TABHArr;
	if (i_isNext)
	{
		int index = 0;
		for (auto it = tabArr.begin(); it != tabArr.end(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData == nullptr)
			{
				index++;
				continue;
			}
			if (focusData->mHashId == i_hashId)
				return index;
			index++;
		}
	}
	else
	{
		int index = tabArr.size() - 1;
		for (auto it = tabArr.rbegin(); it != tabArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData == nullptr)
			{
				index--;
				continue;
			}
			if (focusData->mHashId == i_hashId)
				return index;
			index--;
		}
	}
	return -1;
}

int GameFileParse::checkTABVNode(std::string i_hashId, bool i_isNext)
{
	std::vector<GameFocusData*> tabArr = _TABVArr;
	if (i_isNext)
	{
		int index = 0;
		for (auto it = tabArr.begin(); it != tabArr.end(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData == nullptr)
			{
				index++;
				continue;
			}
			if (focusData->mHashId == i_hashId)
				return index;
			index++;
		}
	}
	else
	{
		int index = tabArr.size() - 1;
		for (auto it = tabArr.rbegin(); it != tabArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData == nullptr)
			{
				index--;
				continue;
			}
			if (focusData->mHashId == i_hashId)
				return index;
			index--;
		}
	}
	return -1;
}

std::string GameFileParse::checkNextTABNode(int i_index, bool i_isTABH)
{
	std::vector<GameFocusData*> tabArr;
	if (i_isTABH)
		tabArr = _TABHArr;
	else
		tabArr = _TABVArr;

	if (i_index < 0 || i_index >= tabArr.size())
		return "";
	if (i_index == tabArr.size() - 1)
		return tabArr[i_index]->mHashId;
	return tabArr[i_index + 1]->mHashId;
}

std::string GameFileParse::checkPreTABNode(int i_index, bool i_isTABH)
{
	std::vector<GameFocusData*> tabArr;
	if (i_isTABH)
		tabArr = _TABHArr;
	else
		tabArr = _TABVArr;

	if (i_index < 0 || i_index >= tabArr.size())
		return "";
	if (i_index == 0)
		return tabArr[0]->mHashId;
	return tabArr[i_index - 1]->mHashId;
}

std::string GameFileParse::checkNextTABNode(std::string i_hashId, bool i_isTABH)
{
	std::vector<GameFocusData*> tabArr;
	if (i_isTABH)
		tabArr = _TABHArr;
	else
		tabArr = _TABVArr;

	if (tabArr.size() <= 1)
		return "";

	std::string hashId = "";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkNextTABNode---start---%s---%s", i_hashId.c_str(), hashId.c_str());
	for (auto it = tabArr.rbegin(); it != tabArr.rend(); it++)
	{
		GameFocusData* focusData = *it;
		if (focusData)
		{
			if (focusData->mHashId == i_hashId)
			{
				GameHelper::GetInstance()->PrintLog("---GameFileParse::checkNextTABNode---found---%s", hashId.c_str());
				return hashId;
			}
			hashId = focusData->mHashId;
		}
	}

	auto it = tabArr.rbegin();
	hashId = (*it)->mHashId;
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkNextTABNode---%s", hashId.c_str());
	return hashId;
}

std::string GameFileParse::checkPreTABNode(std::string i_hashId, bool i_isTABH)
{
	std::vector<GameFocusData*> tabArr;
	if (i_isTABH)
		tabArr = _TABHArr;
	else
		tabArr = _TABVArr;

	if (tabArr.size() <= 1)
		return "";

	std::string hashId = "";
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkPreTABNode---start---%s---%s", i_hashId.c_str(), hashId.c_str());
	for (auto it = tabArr.begin(); it != tabArr.end(); it++)
	{
		GameFocusData* focusData = *it;
		if (focusData)
		{
			if (focusData->mHashId == i_hashId)
			{
				GameHelper::GetInstance()->PrintLog("---GameFileParse::checkPreTABNode---found---%s", hashId.c_str());
				return hashId;
			}
			hashId = focusData->mHashId;
		}
	}

	auto it = tabArr.begin();
	hashId = (*it)->mHashId;
	GameHelper::GetInstance()->PrintLog("---GameFileParse::checkPreTABNode---%s", hashId.c_str());
	return hashId;
}

/////////////// Key binds ///////////////

bool GameFileParse::checkKeyBindNode(int i_key, std::string i_hashId)
{
	switch (i_key)
	{
	case 99:
		for (auto it = _XArr.rbegin(); it != _XArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	case 100:
		for (auto it = _YArr.rbegin(); it != _YArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	case 104:
		for (auto it = _LTArr.rbegin(); it != _LTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	case 105:
		for (auto it = _RTArr.rbegin(); it != _RTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	case 108:
		for (auto it = _STARTArr.rbegin(); it != _STARTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	case 109:
		for (auto it = _SELECTArr.rbegin(); it != _SELECTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
					return true;
			}
		}
		break;
	}
	return false;
}

bool GameFileParse::getKeyBindNode(int i_key, std::string i_hashId, Vec2* i_pos)
{
	switch (i_key)
	{
	case 99:
		for (auto it = _XArr.rbegin(); it != _XArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	case 100:
		for (auto it = _YArr.rbegin(); it != _YArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	case 104:
		for (auto it = _LTArr.rbegin(); it != _LTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	case 105:
		for (auto it = _RTArr.rbegin(); it != _RTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	case 108:
		for (auto it = _STARTArr.rbegin(); it != _STARTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	case 109:
		for (auto it = _SELECTArr.rbegin(); it != _SELECTArr.rend(); it++)
		{
			GameFocusData* focusData = *it;
			if (focusData)
			{
				if (focusData->mHashId == i_hashId)
				{
					i_pos->x = focusData->mX;
					i_pos->y = focusData->mY;
					return true;
				}
			}
		}
		break;
	}
	return false;
}
