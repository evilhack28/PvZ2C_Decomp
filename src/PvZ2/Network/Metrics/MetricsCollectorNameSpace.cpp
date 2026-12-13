//
//  MetricsCollectorNameSpace.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-21.
//

#include "SexyAppFramework/Common.h"

#include "MetricsCollector.h"
#include "ProfileMgr.h"
#include "DNode/DString.h"
#include "LawnApp.h"
#include "Board.h"
#include "WorldMap.h"
#include "WorldData.h"
#include "PlayerInfo.h"
#include "NameMapper.h"
#include "PlantAccessoryMgr.h"
#include "DangerRoomManager.h"

/////////////// Accessors ///////////////

std::string MetricsCollectorNameSpace::GetPCPID()
{
	return ProfileMgr::GetInstance().GetAccountName();
}

bool MetricsCollectorNameSpace::IsFBConnected()
{
	return false;
}

int MetricsCollectorNameSpace::GetNumFacebookFriends()
{
	return 0;
}

std::string MetricsCollectorNameSpace::GetSNSUserID()
{
	return "unknown";
}

std::string MetricsCollectorNameSpace::GetUserGender()
{
	return "unknown";
}

/////////////// Logic ///////////////

int MetricsCollectorNameSpace::GetFestivalLevelDifficutly(int i_level)
{
	switch (i_level)
	{
	case 1:
		return 1;
	case 2:
		return 3;
	default:
		return 0;
	}
}

int MetricsCollectorNameSpace::TranslateEndOfGame(BoardResult i_result)
{
	switch (i_result)
	{
	case BOARDRESULT_WON:
		return 1;
	case BOARDRESULT_LOST:
		return 2;
	case BOARDRESULT_RESTART:
		return 3;
	case BOARDRESULT_QUIT:
		return 4;
	case BOARDRESULT_QUIT_APP:
		return 5;
	default:
		return -1;
	}
}

DString MetricsCollectorNameSpace::GetPlantName(const std::string& i_plantName, int i_level)
{
	DString result;
	result.format("Plant_%s_%02d", i_plantName.c_str(), i_level);
	return result;
}

DString MetricsCollectorNameSpace::GetPlantName2(const std::string& i_plantName)
{
	DString result;
	result.format("plant_%s", i_plantName.c_str());
	return result;
}

std::string MetricsCollectorNameSpace::GetCurrentLevel()
{
	if (gLawnApp->m_board)
	{
		return gLawnApp->m_board->GetLevel();
	}
	return "";
}

std::string MetricsCollectorNameSpace::GetCurrentWorld()
{
	WorldMap* worldMap = gLawnApp->GetWorldMap();
	if (worldMap)
	{
		WorldData* world = worldMap->GetCurrentWorld();
		if (world)
		{
			return world->m_worldName;
		}
	}
	if (gLawnApp->m_board)
	{
		WorldData* world = WorldMapUtils::GetWorldData()->FindWorldDataByLevelName(gLawnApp->m_board->GetLevel());
		if (world)
		{
			return world->m_worldName;
		}
	}
	return "";
}

DString MetricsCollectorNameSpace::PlantNum(const std::string& i_plantName, int i_level)
{
	DString plantName = GetPlantName(i_plantName, i_level);
	DString result;
	result.join({DString(plantName.c_str()), DString(1)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::AvatarNum(const std::string& i_avatarName)
{
	std::string avatarName = "Costume_" + i_avatarName;
	DString result;
	result.join({DString(avatarName), DString(1)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::AccessoryNum(const std::string& i_accessoryName)
{
	DString result;
	result.join({DString("Equipment_" + i_accessoryName), DString(1)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::PlantPieceNum(const std::string& i_plantName, int i_num)
{
	std::string plantName = "Plantfragment_" + i_plantName;
	DString result;
	result.join({DString(plantName), DString(i_num)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::AvatarPieceNum(const std::string& i_avatarName, int i_num)
{
	std::string avatarName = "Costumefragment_" + i_avatarName;
	DString result;
	result.join({DString(avatarName), DString(i_num)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::AccessoryPieceNum(const std::string& i_accessoryName, int i_num)
{
	DString result;
	result.join({DString("Equipmentfragment_" + i_accessoryName), DString(i_num)}, ",");
	return result;
}

DString MetricsCollectorNameSpace::GetAvatar2(const std::string& i_avatarName, int i_level)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string avatarName = "avatar_" + i_avatarName;
		result.join({DString(avatarName), DString(1)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetNewAvatar2(const std::string& i_avatarName, int i_level)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string avatarName = "new_avatar_" + i_avatarName;
		result.join({DString(avatarName), DString(1)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetPlantPiece2(const std::string& i_plantName, int i_num)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string plantName = "plant_piece_" + i_plantName;
		result.join({DString(plantName), DString(i_num)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetAvatarPiece2(const std::string& i_avatarName, int i_num)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string avatarName = "avatar_piece_" + i_avatarName;
		result.join({DString(avatarName), DString(i_num)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetNewAvatarPiece2(const std::string& i_avatarName, int i_num)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string avatarName = "new_avatar_piece_" + i_avatarName;
		result.join({DString(avatarName), DString(i_num)}, ",");
	}
	return result;
}

/////////////// Currency ///////////////

DString MetricsCollectorNameSpace::GetStar(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	WorldMapList* worldList = gLawnApp->GetWorldMapList();
	int stars = 0;
	if (profile && worldList)
	{
		std::string world = "egypt";
		for (MapListNode& node : worldList->MapList)
		{
			if (!(node.MapName == "tutorial"))
			{
				stars += profile->GetStarsCompletedInWorld(node.MapName);
			}
		}
	}
	return result.join({DString("Star"), DString(i_num), DString(stars + i_num), DString(stars)}, ",");
}

DString MetricsCollectorNameSpace::GetBeforeStar(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	WorldMapList* worldList = gLawnApp->GetWorldMapList();
	int stars = 0;
	if (profile && worldList)
	{
		std::string world = "egypt";
		for (MapListNode& node : worldList->MapList)
		{
			if (!(node.MapName == "tutorial"))
			{
				stars += profile->GetStarsCompletedInWorld(node.MapName);
			}
		}
	}
	return result.join({DString("Star"), DString(i_num), DString(stars), DString(stars - i_num)}, ",");
}

DString MetricsCollectorNameSpace::GetBeforeStarNum(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	WorldMapList* worldList = gLawnApp->GetWorldMapList();
	int stars = 0;
	if (profile && worldList)
	{
		std::string world = "egypt";
		for (MapListNode& node : worldList->MapList)
		{
			if (!(node.MapName == "tutorial"))
			{
				stars += profile->GetStarsCompletedInWorld(node.MapName);
			}
		}
	}
	result = stars - i_num;
	return result;
}

DString MetricsCollectorNameSpace::GetUseStar(int i_num)
{
	int num = abs(i_num);
	int change = -num;
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	WorldMapList* worldList = gLawnApp->GetWorldMapList();
	int stars = 0;
	if (profile && worldList)
	{
		std::string world = "egypt";
		for (MapListNode& node : worldList->MapList)
		{
			if (!(node.MapName == "tutorial"))
			{
				stars += profile->GetStarsCompletedInWorld(node.MapName);
			}
		}
	}
	return result.join({DString("Star"), DString(change), DString(stars), DString(stars + num)}, ",");
}

DString MetricsCollectorNameSpace::GetUseCoin(int i_num)
{
	int num = abs(i_num);
	int change = -num;
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int coins = 0;
	if (profile)
	{
		coins = profile->GetNumCoins();
	}
	return result.join({DString("Coin"), DString(change), DString(coins), DString(coins + num)}, ",");
}

DString MetricsCollectorNameSpace::GetUsePaidGem(int i_num)
{
	int num = abs(i_num);
	int change = -num;
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int gems = 0;
	if (profile)
	{
		gems = profile->GetRechargeGems();
	}
	return result.join({DString("PaidGem"), DString(change), DString(gems), DString(gems + num)}, ",");
}

DString MetricsCollectorNameSpace::GetUseFreeGem(int i_num)
{
	int num = abs(i_num);
	int change = -num;
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int gems = 0;
	if (profile)
	{
		gems = profile->GetGiveGems();
	}
	return result.join({DString("FreeGem"), DString(change), DString(gems), DString(gems + num)}, ",");
}

DString MetricsCollectorNameSpace::GetUseFreeCuke(int i_num)
{
	int num = abs(i_num);
	int change = -num;
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int uses = 0;
	if (profile)
	{
		uses = profile->GetPowerupUsesLeft("poweruptacticalcuke");
	}
	return result.join({DString("FreePowerupTacticalCuke"), DString(change), DString(uses), DString(uses + num)}, ",");
}

DString MetricsCollectorNameSpace::GetCoin(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int coins = 0;
	if (profile)
	{
		coins = profile->GetNumCoins();
	}
	return result.join({DString("Coin"), DString(i_num), DString(coins + i_num), DString(coins)}, ",");
}

DString MetricsCollectorNameSpace::GetPaidGem(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int gems = 0;
	if (profile)
	{
		gems = profile->GetRechargeGems();
	}
	return result.join({DString("PaidGem"), DString(i_num), DString(gems + i_num), DString(gems)}, ",");
}

DString MetricsCollectorNameSpace::GetFreeGem(int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int gems = 0;
	if (profile)
	{
		gems = profile->GetGiveGems();
	}
	return result.join({DString("FreeGem"), DString(i_num), DString(gems + i_num), DString(gems)}, ",");
}

DString MetricsCollectorNameSpace::GetKey(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int keys = 0;
	if (profile)
	{
		keys = profile->GetNumKeys(i_name);
	}
	return result.join({DString(i_name), DString(i_num), DString(keys + i_num), DString(keys)}, ",");
}

DString MetricsCollectorNameSpace::GetMaterial(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	int count = 0;
	if (profile)
	{
		count = profile->GetMaterialNum(i_name);
	}
	return result.join({DString(i_name), DString(i_num), DString(count + i_num), DString(count)}, ",");
}

DString MetricsCollectorNameSpace::GetPlantPiece(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		int count = profile->GetPlantPieceCount(i_name);
		std::string name = "Plantfragment_" + i_name;
		result.join({DString(name), DString(i_num), DString(count + i_num), DString(count)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetAccessoryPiece(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		int count = profile->GetAccessoryPieceCount(i_name);
		std::string name = "Equipmentfragment_" + i_name;
		result.join({DString(name), DString(i_num), DString(count + i_num), DString(count)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetAvatarPiece(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		int count = profile->GetAvatarPiecesCount(i_name, E_AVATAR_NORMAL);
		std::string name = "Costumefragment_" + i_name;
		result.join({DString(name), DString(i_num), DString(count + i_num), DString(count)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetNewAvatarPiece(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		int count = profile->GetNewAvatarPiecesCount(PlantNewAvatarPieceMapper::GetInstance().GetIdForName(i_name));
		std::string name = "Costumefragment_" + i_name;
		result.join({DString(name), DString(i_num), DString(count + i_num), DString(count)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetAvatar(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		if (i_num > 0)
		{
			if (profile->IsPlantAvatarUnLocked(i_name, E_AVATAR_NORMAL))
			{
				std::string name = "Costume_" + i_name;
				result.join({DString(name), DString(i_num), DString(i_num), DString(0)}, ",");
			}
			else
			{
				result = GetAvatarPiece(i_name, 10);
			}
		}
		else
		{
			std::string name = "Costume_" + i_name;
			result.join({DString(name), DString(i_num), DString(i_num + 1), DString(1)}, ",");
		}
	}
	return result;
}

DString MetricsCollectorNameSpace::GetAccessory(const std::string& i_name, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		if (i_num > 0)
		{
			if (PlantAccessoryMgr::GetInstance().CanExchangeAccessory())
			{
				std::string name = "Equipment_" + i_name;
				result.join({DString(name), DString(i_num), DString(i_num), DString(0)}, ",");
			}
			else
			{
				result = GetAccessoryPiece(i_name, 10);
			}
		}
		else
		{
			std::string name = "Equipment_" + i_name;
			result.join({DString(name), DString(i_num), DString(i_num + 1), DString(1)}, ",");
		}
	}
	return result;
}

DString MetricsCollectorNameSpace::GetNewAvatar(const std::string& i_name, int i_num)
{
	DString result;
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::string name = "CostumeNewAvatar_" + i_name;
		result.join({DString(name), DString(i_num), DString(i_num), DString(0)}, ",");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetPlant(const std::string& i_plantName, int i_level, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		if (i_num > 0)
		{
			if (profile->GetIsPlantUnlocked(i_plantName))
			{
				DString plantName = GetPlantName(i_plantName, i_level);
				result.join({DString(plantName.c_str()), DString(i_num), DString(i_num), DString(0)}, ",");
			}
			else
			{
				result = GetPlantPiece(i_plantName, 10);
			}
		}
		else
		{
			DString plantName = GetPlantName(i_plantName, i_level);
			result.join({DString(plantName.c_str()), DString(i_num), DString(i_num + 1), DString(1)}, ",");
		}
	}
	return result;
}

DString MetricsCollectorNameSpace::GetPlant2(const std::string& i_plantName, int i_level, int i_num)
{
	DString result;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		if (i_num > 0)
		{
			if (profile->GetIsPlantUnlocked(i_plantName))
			{
				DString plantName = GetPlantName2(i_plantName);
				result.join({DString(plantName.c_str()), DString(i_num)}, ",");
			}
			else
			{
				result = GetPlantPiece2(i_plantName, 10);
			}
		}
		else
		{
			DString plantName = GetPlantName2(i_plantName);
			result.join({DString(plantName.c_str()), DString(i_num)}, ",");
		}
	}
	return result;
}

/////////////// Names ///////////////

const char* MetricsCollectorNameSpace::GetMetricsPlantNameForPlantType(const std::string& i_plantType)
{
	if (i_plantType == "repeater")
	{
		return "Repeater";
	}
	if (i_plantType == "peashooter")
	{
		return "Peashooter";
	}
	if (i_plantType == "threepeater")
	{
		return "Threepeater";
	}
	if (i_plantType == "wallnut")
	{
		return "Wallnut";
	}
	if (i_plantType == "sunflower")
	{
		return "Sunflower";
	}
	if (i_plantType == "potatomine")
	{
		return "PotatoMine";
	}
	if (i_plantType == "cabbagepult")
	{
		return "Cabbagepult";
	}
	if (i_plantType == "bloomerang")
	{
		return "Bloomerang";
	}
	if (i_plantType == "iceburg")
	{
		return "IcebergLettuce";
	}
	if (i_plantType == "bonkchoy")
	{
		return "BonkChoy";
	}
	if (i_plantType == "gravebuster")
	{
		return "Gravebuster";
	}
	if (i_plantType == "twinsunflower")
	{
		return "TwinSunflowers";
	}
	if (i_plantType == "kernelpult")
	{
		return "Kernelpult";
	}
	if (i_plantType == "snapdragon")
	{
		return "Snapdragon";
	}
	if (i_plantType == "coconutcannon")
	{
		return "CoconutCannon";
	}
	if (i_plantType == "springbean")
	{
		return "SpringBean";
	}
	if (i_plantType == "cherry_bomb")
	{
		return "CherryBomb";
	}
	if (i_plantType == "spikerock")
	{
		return "Spikerock";
	}
	if (i_plantType == "splitpea")
	{
		return "Splitpea";
	}
	if (i_plantType == "chilibean")
	{
		return "Chilibean";
	}
	if (i_plantType == "lightningreed")
	{
		return "LightningReed";
	}
	if (i_plantType == "peapod")
	{
		return "PeaPod";
	}
	if (i_plantType == "melonpult")
	{
		return "MelonPult";
	}
	if (i_plantType == "torchwood")
	{
		return "Torchwood";
	}
	if (i_plantType == "wintermelon")
	{
		return "WinterMelon";
	}
	if (i_plantType == "jalapeno")
	{
		return "Jalepeno";
	}
	if (i_plantType == "powerlily")
	{
		return "PowerLily";
	}
	if (i_plantType == "imitater")
	{
		return "Imitater";
	}
	if (i_plantType == "snowpea")
	{
		return "SnowPea";
	}
	if (i_plantType == "squash")
	{
		return "Squash";
	}
	if (i_plantType == "tallnut")
	{
		return "TallNut";
	}
	if (i_plantType == "spikeweed")
	{
		return "Spikeweed";
	}
	return i_plantType.c_str();
}

DString MetricsCollectorNameSpace::GetFestivalLevelName(int i_festival, int i_level)
{
	switch (i_festival)
	{
	case 0:
		return DString("Crazyyeti" + Sexy::StrFormat("_%02d", i_level + 1));
	case 1:
		return DString("Gargantuarcrisis" + Sexy::StrFormat("_%02d", i_level + 1));
	case 2:
		return DString("Devilinvade" + Sexy::StrFormat("_%02d", i_level + 1));
	case 3:
		return DString("Wealthgod" + Sexy::StrFormat("_%02d", i_level + 1));
	default:
		return DString("");
	}
}

DString MetricsCollectorNameSpace::GetMissionName(const std::string& i_missionName)
{
	DString result(i_missionName);
	if (result.findString("dangerroom") != -1)
	{
		result += "_";
		result += DangerRoomManager::GetInstancePtr()->GetNextLevel();
	}
	else if (result.findString("challenge") == -1)
	{
		ssize_t pos = result.findNumber();
		if (pos != -1)
		{
			DString name = result.subString(0, pos - 1);
			DString level = result.subString(pos);
			result.format("%s_%02d", name.c_str(), level.toInt());
		}
	}
	return result;
}

DString MetricsCollectorNameSpace::GetActivityMissionName(const std::string& i_missionName)
{
	DString result(i_missionName);
	if (result.findString("festival_lv2") != -1)
	{
		if (result.findString("easy") != -1)
		{
			result = "Crazyyeti_01";
		}
		else if (result.findString("normal") != -1)
		{
			result = "Crazyyeti_02";
		}
		else if (result.findString("hard") != -1)
		{
			result = "Crazyyeti_03";
		}
	}
	else if (result.findString("festival_lv1") != -1)
	{
		if (result.findString("easy") != -1)
		{
			result = "Gargantuarcrisis_01";
		}
		else if (result.findString("normal") != -1)
		{
			result = "Gargantuarcrisis_02";
		}
		else if (result.findString("hard") != -1)
		{
			result = "Gargantuarcrisis_03";
		}
	}
	else if (result.findString("festival_lv3") != -1)
	{
		if (result.findString("easy") != -1)
		{
			result = "Devilinvade_01";
		}
		else if (result.findString("normal") != -1)
		{
			result = "Devilinvade_02";
		}
		else if (result.findString("hard") != -1)
		{
			result = "Devilinvade_03";
		}
	}
	else if (result.findString("festival_wealthgod") != -1)
	{
		if (result.findString("easy") != -1)
		{
			result = "Wealthgod_01";
		}
		else if (result.findString("normal") != -1)
		{
			result = "Wealthgod_02";
		}
		else if (result.findString("hard") != -1)
		{
			result = "Wealthgod_03";
		}
	}
	else if (result.findString("Birthdayz") != -1)
	{
		ssize_t pos = result.findNumber();
		if (pos != -1)
		{
			DString level = result.subString(pos);
			result.format("Childrensday_%02d", level.toInt());
		}
	}
	else
	{
		result.findString("vacation_boss");
	}
	return result;
}

DString MetricsCollectorNameSpace::GetPiece()
{
	DString result;
	std::vector<DString> pieces;
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		for (CollectedPiece& piece : gLawnApp->m_board->m_pendingCollectedPiece)
		{
			switch (piece.pieceType)
			{
			case PT_PLANT_PIECE:
			{
				int count = profile->GetPlantPieceCount(piece.pieceName);
				int num = piece.pieceCount;
				std::string name = "Plantfragment_" + piece.pieceName;
				DString item;
				item.join({DString(name), DString(num), DString(count + num), DString(count)}, ",");
				pieces.push_back(item);
				break;
			}
			case PT_AVATAR_PIECE:
			{
				int count = profile->GetAvatarPiecesCount(piece.pieceName, piece.avatarPieceType);
				int num = piece.pieceCount;
				std::string name = "Costumefragment_" + piece.pieceName;
				DString item;
				item.join({DString(name), DString(num), DString(count + num), DString(count)}, ",");
				pieces.push_back(item);
				break;
			}
			case PT_ACESSORY:
			{
				int count = profile->GetAccessoryPieceCount(piece.pieceName);
				int num = piece.pieceCount;
				std::string name = "Equipmentfragment_" + piece.pieceName;
				DString item;
				item.join({DString(name), DString(num), DString(count + num), DString(count)}, ",");
				pieces.push_back(item);
				break;
			}
			}
		}
	}
	return result.join(pieces, ";");
}
