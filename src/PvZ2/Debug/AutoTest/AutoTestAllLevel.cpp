//
//  AutoTestAllLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-16.
//

#include "SexyAppFramework/Common.h"

#include "AutoTest.h"
#include "LawnApp.h"
#include "Board.h"
#include "SeedChooser.h"
#include "CrazyNPCManager.h"
#include "WorldMap.h"
#include "UniverseMap.h"
#include "WorldMapUtils.h"
#include "WorldData.h"
#include "DebugLog.h"
#include "Cheats.h"
#include "PVZ2UIDialog.h"
#include "PrimeText_Game.h"
#include "GameStateMgr.h"
#include "ReflectionBuilder.h"
#include "PooyanModule.h"
#include "TimeMgr.h"
#include "PVZCheats.h"

static std::string sEmptyWorld;

/////////////// Lifecycle ///////////////

AutoTestAllLevel::AutoTestAllLevel() :
	m_currentLevel(NULL),
	m_needChangeLevel(NULL),
	m_curWorldIndex(1),
	m_curLevelIndex(0)
{
	m_vecWorldMap.clear();
	gMessageRouter->Subscribe(&Message::changeAutoTestStartLevel, Sexy::MakeDelegate(*this, &AutoTestAllLevel::ChangeStartLevel));
}

AutoTestAllLevel::~AutoTestAllLevel()
{
	gMessageRouter->Unsubscribe(this);
}

/////////////// Logic ///////////////

void AutoTestAllLevel::updateState(bool i_isOn)
{
	if (i_isOn)
	{
		PVZCheats::CheatSkipAllTutorials();
		CheatManager::GetInstancePtr()->SetToggleValue("FastMotion", true);
		TimeMgr::GetInstancePtr()->SetTimeScale(5.0f);
		gMessageRouter->Subscribe(&Message::UniverseMapReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoEnterWorld)));
		gMessageRouter->Subscribe(&Message::SeedChooserReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::SkipSeedChooser)));
		gMessageRouter->Subscribe(&Message::PooyanReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::SkipPooyan)));
		gMessageRouter->Subscribe(&Message::AutoTestStartAllLevel, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoStartLevelFight)));
		gMessageRouter->Subscribe(&Message::AutoTestShowOverWinUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoFinishWinLevel)));
		gMessageRouter->Subscribe(&Message::AutoTestShowOverLoseUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoFinishLoseLevel)));
		gMessageRouter->Subscribe(&Message::AutoTestCloseOverUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoStartNextLevel)));
		gMessageRouter->Subscribe(&Message::AutoTestConfirmStartMiniGame, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::ConfirmStartMiniGame)));
		gMessageRouter->Subscribe(&Message::PlantDied, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestPLantDie));
		gMessageRouter->Subscribe(&Message::ZombieCloseToHouse, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestZombieCloseToHouse));
		gMessageRouter->Subscribe(&Message::AirshipSetPercentage, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestSkyCityDamage));
		m_vecIgnoreLevel.clear();
		m_vecIgnoreLevel.push_back("beach7");
		m_vecIgnoreLevel.push_back("dino3");
		m_vecIgnoreLevel.push_back("dino5");
		m_vecIgnoreLevel.push_back("dino8");
		m_vecIgnoreLevel.push_back("dino17");
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap && worldMap->GetCurrentWorld())
		{
			if (m_vecWorldMap.empty())
			{
				const WorldMapList* mapList = WorldMapUtils::GetWorldMapList();
				for (int i = 0; i < mapList->MapList.size(); i++)
				{
					const std::string& name = mapList->MapList[i].MapName;
					if (mapList->IsWorldEnabled(name))
						m_vecWorldMap.push_back(name);
				}
			}
			AutoEnterLevel();
		}
	}
	else
	{
		CheatManager::GetInstancePtr()->SetToggleValue("FastMotion", false);
		gMessageRouter->Unsubscribe(&Message::UniverseMapReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoEnterWorld)));
		gMessageRouter->Unsubscribe(&Message::SeedChooserReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::SkipSeedChooser)));
		gMessageRouter->Unsubscribe(&Message::PooyanReady, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::SkipPooyan)));
		gMessageRouter->Unsubscribe(&Message::AutoTestStartAllLevel, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoStartLevelFight)));
		gMessageRouter->Unsubscribe(&Message::AutoTestShowOverWinUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoFinishWinLevel)));
		gMessageRouter->Unsubscribe(&Message::AutoTestShowOverLoseUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoFinishLoseLevel)));
		gMessageRouter->Unsubscribe(&Message::AutoTestCloseOverUINotify, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoStartNextLevel)));
		gMessageRouter->Unsubscribe(&Message::AutoTestConfirmStartMiniGame, Sexy::Delegate0(Sexy::MakeDelegate(*this, &AutoTestAllLevel::ConfirmStartMiniGame)));
		gMessageRouter->Unsubscribe(&Message::PlantDied, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestPLantDie));
		gMessageRouter->Unsubscribe(&Message::ZombieCloseToHouse, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestZombieCloseToHouse));
		gMessageRouter->Unsubscribe(&Message::AirshipSetPercentage, Sexy::MakeDelegate(*this, &AutoTestAllLevel::AutoTestSkyCityDamage));
	}
}

void AutoTestAllLevel::SkipSeedChooser()
{
	gLawnApp->m_board->GetSeedChooser()->AutoSelectSeedsAndFinalize();
}

void AutoTestAllLevel::AutoTestZombieCloseToHouse(Zombie* i_zmobie)
{
	if (gLawnApp->m_board)
		gLawnApp->m_board->DestroyAllZombies();
}

void AutoTestAllLevel::ConfirmStartMiniGame()
{
	gMessageRouter->Post(&Message::StartGameButtonPressed);
}

void AutoTestAllLevel::AutoFinishWinLevel()
{
	gMessageRouter->Post(&Message::AutoTestLevelWinFinishNotify);
}

void AutoTestAllLevel::AutoFinishLoseLevel()
{
	gMessageRouter->Post(&Message::AutoTestLevelLoseFinishNotify);
}

void AutoTestAllLevel::AutoConfirmOver()
{
	gLawnApp->KillPVZ2Dialog();
}

void AutoTestAllLevel::AutoTestSkyCityDamage(float i_Percent)
{
	if (i_Percent < 90.0f)
	{
		if (gLawnApp->m_board)
		{
			gLawnApp->m_board->DestroyAllZombies();
			gMessageRouter->Post(&Message::ReviveSucceed);
		}
	}
}

void AutoTestAllLevel::ForceFinishLevel()
{
	gLawnApp->m_board->DestroyAllZombies();
	Board* board = gLawnApp->m_board;
	if (board->GetState() != BOARDSTATE_TUTORIAL && board->GetState() != BOARDSTATE_PLAYING_LEVEL)
	{
		Sexy::OutputDebugStrF("*** Can't complete level until actual gameplay state!\n");
		return;
	}
	board->m_boardState = BOARDSTATE_ENDLEVEL;
	gLawnApp->GetNarrationSystem()->ForceEndNarrative();
	gLawnApp->m_board->PlayerWon();
}

void AutoTestAllLevel::AutoStartLevelFight()
{
	AutoTestInitPlantPlace("test");
}

void AutoTestAllLevel::AutoEnterWorld()
{
	WorldMap* worldMap = gLawnApp->GetWorldMap();
	if (worldMap)
	{
		UniverseMap* universeMap = worldMap->GetUniverseMap();
		if (universeMap && m_currentLevel)
			universeMap->enterWorldAction(m_currentLevel->GetWorldDataPtr()->m_worldId - 1);
	}
	AutoStartFirstLevel();
}

void AutoTestAllLevel::AutoEnterLevel()
{
	if (m_vecLevel.size() == 0)
	{
		m_curLevelIndex = 0;
		m_curWorldIndex = 1;
		RefreshNewLevelList(m_vecLevel);
	}
	m_currentLevel = WorldMapUtils::GetWorldDataForEdit()->FindEventByLevelName(m_vecLevel[m_curLevelIndex]);
	if (m_currentLevel)
		gLawnApp->GetWorldMap()->GetUniverseMap()->TransitionToUniverse(false);
}

void AutoTestAllLevel::AutoStartFirstLevel()
{
	if (m_needChangeLevel)
	{
		RefreshNewLevelList(m_vecLevel);
		StartCurrentLevel(m_vecLevel[m_curLevelIndex]);
		m_needChangeLevel = NULL;
	}
	else
	{
		m_curLevelIndex = 0;
		m_curWorldIndex = 1;
		RefreshNewLevelList(m_vecLevel);
		StartCurrentLevel(m_vecLevel[m_curLevelIndex]);
	}
}

void AutoTestAllLevel::RefreshNewLevelList(std::vector<std::string>& vecLevel)
{
	vecLevel.clear();
	int worldIndex = m_curWorldIndex;
	if (worldIndex < m_vecWorldMap.size())
	{
		std::string world = m_vecWorldMap[worldIndex];
		std::vector<const MapEventItem*> events;
		WorldMapUtils::GetOrderedMainSpinePath(world, events);
		for (const MapEventItem* event : events)
		{
			if (event->GetEventType() == MAPEVENT_LEVEL_ENTRANCE)
				vecLevel.push_back(event->GetDataString());
		}
	}
}

void AutoTestAllLevel::AutoTestPLantDie(Plant* i_plant)
{
	if (!gLawnApp->m_board)
		return;
	if (m_strAimUsePlant.empty())
		return;
	for (int x = 0; x < 5; x++)
	{
		for (int y = 0; y < 5; y++)
		{
			if (!gLawnApp->m_board->GetPlantAt(x, y, ""))
				gLawnApp->m_board->TestSpawnPlant(m_strAimUsePlant, x, y);
		}
	}
}

void AutoTestAllLevel::SkipPooyan()
{
	PooyanModule* module = gLawnApp->m_board->GetLevelModuleManager()->GetModuleByClass<PooyanModule>();
	if (module && module->GetPooyanShooterChooseUI())
	{
		module->GetPooyanShooterChooseUI()->ButtonDepress(7);
	}
}

void AutoTestAllLevel::ChangeStartLevel(const std::string& i_level)
{
	if (m_vecWorldMap.empty())
	{
		const WorldMapList* mapList = WorldMapUtils::GetWorldMapList();
		for (int i = 0; i < mapList->MapList.size(); i++)
		{
			const std::string& name = mapList->MapList[i].MapName;
			if (mapList->IsWorldEnabled(name))
				m_vecWorldMap.push_back(name);
		}
	}
	m_needChangeLevel = WorldMapUtils::GetWorldDataForEdit()->FindEventByLevelName(i_level);
	if (m_needChangeLevel)
	{
		int worldIndex = 0;
		for (std::vector<std::string>::iterator it = m_vecWorldMap.begin(); it != m_vecWorldMap.end(); ++it)
		{
			std::string world = *it;
			size_t pos = i_level.find(world, 0);
			if (pos != std::string::npos)
			{
				size_t start = pos + strlen(world.c_str());
				m_curWorldIndex = worldIndex;
				std::string level = i_level.substr(start);
				m_curLevelIndex = atoi(level.c_str()) - 1;
				RefreshNewLevelList(m_vecLevel);
				break;
			}
			worldIndex++;
		}
		CheatManager::GetInstancePtr()->SetToggleValue("AutoTestAllLevel", true);
	}
}

void AutoTestAllLevel::StartCurrentLevel(std::string strLevel)
{
	if (WorldMapUtils::GetWorldDataForEdit()->FindEventByLevelName(strLevel))
	{
		if ("kongfu13" != strLevel)
		{
			std::string log = StrFormat("[AutoTest-- AllLevel: %s Level]", strLevel.c_str());
			DebugLog::GetInstancePtr()->SendLog(log, DebugLog_LoadGroup, DebugPath_File);
			gGameStateMgr->StartLevel(sEmptyWorld, strLevel, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
			m_strLevelName = strLevel;
		}
		else
		{
			strLevel = m_vecLevel[++m_curLevelIndex];
			gGameStateMgr->StartLevel(sEmptyWorld, strLevel, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
			m_strLevelName = strLevel;
			std::string log = StrFormat("[AutoTest-- AllLevel: %s Level]", strLevel.c_str());
			DebugLog::GetInstancePtr()->SendLog(log, DebugLog_LoadGroup, DebugPath_File);
		}
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(AutoTestAllLevel);
