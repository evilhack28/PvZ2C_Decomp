//
//  PVZCheats.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "PVZCheats.h"
#include "PvZ/ProfileMgr.h"
#include "PvZ/PlayerInfo.h"
#include "PvZ/AutoTest.h"
#include "PvZ/CheatUI.h"
#include "PvZ/ProfileUtils.h"
#include "PvZ/Collectable.h"
#include "PvZ/BoardTransforms.h"
#include "PvZ/Zombie.h"
#include "PvZ/Board.h"
#include "PvZ/MetricsCollector.h"
#include "PvZ/SalesUI.h"
#include "PvZ/PlantNewAvatar.h"
#include "PvZ/PVZ2UIDialog.h"
#include "PvZ/DebugLog.h"
#include "PvZ/MagentoService.h"
#include "PvZ/PlantAdventureUI.h"
#include "PvZ/PlantPieceCompletionDlg.h"
#include "PvZ/GridItemVase.h"
#include "PvZ/VaseBreakerModule.h"
#include "PvZ/LawnMower.h"
#include "PvZ/LevelUtils.h"
#include "PvZ/FadeOutOutro.h"
#include "PvZ/WaveGenerator.h"
#include "PvZ/Wave.h"
#include "PvZ/CrazyNPCManager.h"

#include "PvZ/GameStateMgr.h"
#include "PvZ/LawnApp.h"
#include "PvZ/DangerRoomManager.h"
#include "PvZ/DangerRoomModule.h"
#include "PvZ/GameEventMgr.h"
#include "PvZ/ChildrenDayUI.h"
#include "PvZ/FestivalEntranceUI.h"
#include "PvZ/Outros.h"
#include "PvZ/Achievement.h"
#include "PvZ/PlayerInfoLocalSaveData.h"
#include "PvZ/NostalgiaAchievementDialog.h"
#include "PvZ/NewPVPGame.h"
#include "PvZ/PVZPackageNetwork.h"
#include "PvZ/PVZ1ModeUtils.h"
#include "PvZ/FestivalManager.h"
#include "PvZ/ActivityConfig.h"
#include "PvZ/PVZ1ModeNetworkMgr.h"
#include "PvZ/PVZ2UnchartedModeUtils.h"
#include "PvZ/PVZ2UnchartedModeNetworkMgr.h"
#include "PvZ/ArtifactMgr.h"
#include "PvZ/IdentifierMgr.h"
#include "PvZ/NetworkProfileMgr.h"
#include "PvZ/TutorialMgr.h"
#include "PvZ/FishingModuleEditor.h"
#include "PvZ/LevelEditorStatueMaze.h"
#include "PvZ/UIEditor/UIEditor.h"
#include "PvZ/RichmanGuessGameUI.h"
#include "PvZ/DebugCheckUI.h"
#include "PvZ/UIPennyGiftBox.h"
#include "PvZ/RichmanTileEvent.h"
#include "PvZ/RenaiModule.h"
#include "PvZ/LevelModuleManager.h"
#include "PvZ/gameNetWork/NetworkMgr.h"
#include "PvZ/MapEventItem.h"
#include "PvZ/LawnAppEnums.h"
#include "PvZ/IdentityMessages.h"
#include "PvZ/Cheats.h"
#include "PvZ/SaveGameMgr.h"
#include "PvZ/GameCommon.h"
#include "PvZ/StageModule.h"
#include "PvZ/NameMapperEnum.h"
#include "PvZ/NameMapper.h"
#include "PvZ/GameIds.h"
#include "PvZ/PVP/PVPManager.h"
#include "PvZ/WorldMap.h"
#include "PvZ/TimeMgr.h"
#include "PvZ/gameNetWork/ServerTime.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/drivers/app/android/AndroidAppDriver.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

CheatVariable::~CheatVariable()
{
}

CheatGameUnlockToEvent::~CheatGameUnlockToEvent()
{
}

CheatGameStartNarrative::~CheatGameStartNarrative()
{
}

CheatGameSpawnCollectable::~CheatGameSpawnCollectable()
{
}

CheatGameSpawnPlantCommand::~CheatGameSpawnPlantCommand()
{
}

CheatGameStartLevelCommand::~CheatGameStartLevelCommand()
{
}

CheatGameSpawnZombieCommand::~CheatGameSpawnZombieCommand()
{
}

CheatGameSpawnCreatureCommand::~CheatGameSpawnCreatureCommand()
{
}

CheatAutoTestStartLevelCommand::~CheatAutoTestStartLevelCommand()
{
}

CheatDangerRoomStartLevelCommand::~CheatDangerRoomStartLevelCommand()
{
}

CheatAutoTestStartUnlockLevelCommand::~CheatAutoTestStartUnlockLevelCommand()
{
}

CheatPlantsVsZombiesStartWorldCommand::~CheatPlantsVsZombiesStartWorldCommand()
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(CheatVariable);

RT_CLASS_IMPLEMENT(CheatGameFeatureToggle);

RT_CLASS_IMPLEMENT(CheatGameUnlockToEvent);

RT_CLASS_IMPLEMENT(CheatGameStartNarrative);

RT_CLASS_IMPLEMENT(CheatGameSpawnCollectable);

RT_CLASS_IMPLEMENT(CheatGameProfileLockToggle);

RT_CLASS_IMPLEMENT(CheatGameSpawnPlantCommand);

RT_CLASS_IMPLEMENT(CheatGameStartLevelCommand);

RT_CLASS_IMPLEMENT(CheatGameSpawnZombieCommand);

RT_CLASS_IMPLEMENT(CheatGameSpawnCreatureCommand);

RT_CLASS_IMPLEMENT(CheatAutoTestStartLevelCommand);

RT_CLASS_IMPLEMENT(CheatDangerRoomStartLevelCommand);

RT_CLASS_IMPLEMENT(CheatAutoTestStartUnlockLevelCommand);

RT_CLASS_IMPLEMENT(CheatPlantsVsZombiesStartWorldCommand);

/////////////// Logic ///////////////

void CheatVariable::SetValue(float i_value)
{
	m_value = i_value;
	if (m_action)
	{
		m_action(m_value);
	}
}

void CheatVariable::SetValue2(float i_value)
{
	m_value = i_value;
	if (m_action2)
	{
		m_action2(m_type, m_value);
	}
}

bool CheatGameFeatureToggle::GetValue() const
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return false;
	}
	return ProfileMgr::GetInstance().GetCurrentProfile()->GameFeatureIsUnlocked(m_feature);
}

void CheatGameFeatureToggle::SetValue(bool i_newValue)
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return;
	}
	ProfileMgr::GetInstance().GetCurrentProfile()->SetGameFeatureUnlockState(m_feature, i_newValue);
	CrashTracking::Log(StrFormat("PVZ_T: %f - [CHEAT] Cheat %s toggled with Value: %s", PVZ_T(), GetName().c_str(), GetValue() ? "true" : "false"));
}

bool CheatGameProfileLockToggle::GetValue() const
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return false;
	}
	return ProfileMgr::GetInstance().GetReadOnlyMode();
}

void CheatGameProfileLockToggle::SetValue(bool i_newValue)
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return;
	}
	ProfileMgr::GetInstance().SetReadOnlyMode(i_newValue);
	CrashTracking::Log(StrFormat("PVZ_T: %f - [CHEAT] CheatGameProfileLockToggle %s toggled with Value: %s", PVZ_T(), GetName().c_str(), i_newValue ? "true" : "false"));
}

void CheatAutoTestStartLevelCommand::changeLevel()
{
	gMessageRouter->Post(Message::changeAutoTestStartLevel, std::string(m_eventName));
}

void CheatAutoTestStartUnlockLevelCommand::changeLevel()
{
	gMessageRouter->Post(Message::changeAutoTestStartUnlockLevel, std::string(m_eventName));
}

void CheatPlantsVsZombiesStartWorldCommand::changeWorld()
{
	gMessageRouter->Post(Message::changePlantsVsZombiesStartWorld, std::string(m_worldName));
}

void CheatDangerRoomStartLevelCommand::startLevel()
{
	S2C_DangerRoomRecord record;
	Sexy::LazySingleton<DangerRoomManager>::GetInstancePtr()->SetRecord(record);
	DangerRoomModule::StartDangerRoomLevel(m_worldName, false);
}

static std::string sEmptyWorld;

void CheatGameStartLevelCommand::startLevel()
{
	CrashTracking::Log(StrFormat("[#43966] CheatGameStartLevelCommand::startLevel - Loading level from cheats: %s", m_levelName.c_str()));
	gGameStateMgr->StartLevel(sEmptyWorld, m_levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void CheatGameStartNarrative::startNarrative()
{
	if (!gLawnApp->GetNarrationSystem()->IsNarrationActive())
	{
		gLawnApp->GetNarrationSystem()->StartNarrativeID(m_narrative, CrazyNPCManager::NarrativeFinishedDelegate(), "");
	}
}

void CheatGameSpawnCreatureCommand::spawnCreature()
{
	CreatureTypePtr type = ObjectTypeDirectory<CreatureType>::GetInstancePtr()->GetTypeFromTypeName(m_creatureTypeName);
	if (type)
	{
		gLawnApp->m_board->CheatAddCreature(type, -1);
	}
}

extern int cheat_spawn_zombie_row;

extern int cheat_spawn_zombie_level;

void CheatGameSpawnZombieCommand::spawnZombie()
{
	ZombieTypePtr type = ObjectTypeDirectory<ZombieType>::GetInstancePtr()->GetTypeFromTypeName(m_zombieTypeName);
	if (type)
	{
		Zombie* zombie = gLawnApp->m_board->CheatAddZombie(type, cheat_spawn_zombie_row, true);
		zombie->SetCurrentLevel(cheat_spawn_zombie_level);
		zombie->RefreshStats();
	}
}

void CheatGameSpawnCollectable::spawnCollectable()
{
	Collectable* collectable = gLawnApp->m_board->AddCollectable(m_collectableType);
	Sexy::Point pos = BoardTransforms::GridToBoardSpacePos(4, 2);
	collectable->SetPosition(SexyVector3(pos.mX, pos.mY, 0));
	SexyVector3 velocity;
	velocity.x = Sexy::Rand(100.0f) - 50.0f;
	velocity.z = Sexy::Rand(200.0f) + 300.0f;
	collectable->SetMotionNewtonian(velocity, SexyVector3(0, 0, -600.0f), true);
	collectable->SetKeepOnBoard(true);
	collectable->StartExpirationTimerAfterMotion();
}

void CheatGameSpawnPlantCommand::spawnPlant()
{
	PlantTypePtr type = ObjectTypeDirectory<PlantType>::GetInstancePtr()->GetTypeFromTypeName(m_plantTypeName);
	if (type)
	{
		for (int x = 0; x < 5; x++)
		{
			for (int y = 0; y < 10; y++)
			{
				if (gLawnApp->m_board->CanPlantAt(Sexy::Point(x, y), type))
				{
					gLawnApp->m_board->TestSpawnPlant(m_plantTypeName, x, y);
					return;
				}
			}
		}
	}
}

std::string getWorldNameFromEventName(const std::string& i_eventName);

void CheatGameUnlockToEvent::unlockToEvent()
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return;
	}
	if (ProfileUtils::Profile()->GetHasBeenConvertedToNewMap() != m_newMap)
	{
		if (m_newMap)
		{
			ProfileUtils::Profile()->SetMapConversionState(MAPCONVERSION_NotNeeded);
		}
		else
		{
			ProfileUtils::Profile()->SetMapConversionState(MAPCONVERSION_None);
		}
	}
	ProfileUtils::DeleteAndRecreatePlayerInfo(ProfileMgr::GetInstance().GetCurrentProfile());
	if (m_newMap)
	{
		ProfileUtils::CompleteToEventFloodFill(m_eventName, ProfileMgr::GetInstance().GetCurrentProfile());
	}
	std::string eventName = m_eventName;
	std::string worldName = getWorldNameFromEventName(eventName);
	if (!worldName.empty())
	{
		if ("egypt" != worldName)
		{
			PVZCheats::CheatSkipAllTutorials();
			ProfileUtils::Profile()->CompleteNarrationEvent("nar_minigame_intro");
		}
		ProfileUtils::Profile()->SetCurrentLevel(StrFormat("%s%d", worldName.c_str(), 1));
	}
	ProfileUtils::Profile()->ResetStarTotal();
	StrFormat("Completed up to %s!", eventName.c_str());
}

/////////////// Cheats ///////////////

extern bool gUIDebug;

void PVZCheats::SetupCheats()
{
}

void PVZCheats::CheatProfileSuper()
{
}

void PVZCheats::CheatProfileLittleSuper()
{
}

void PVZCheats::CheatCreateSimpleDeviceIDConfig()
{
}

void PVZCheats::CheatShowKeyboard()
{
}

void PVZCheats::CheatMonthlyCard(bool i_enabled)
{
}

void PVZCheats::CheatDrawRSB(bool i_enabled)
{
}

void PVZCheats::CheatDrawGlyphCache(bool i_enabled)
{
	gLawnApp->m_showGlyphCache = i_enabled;
}

void PVZCheats::ShowAdventureUI()
{
	gLawnApp->ShowAdventureOpenedUI();
}

void PVZCheats::CloseSales()
{
	gLawnApp->KillSalesUI();
}

void PVZCheats::CheatChildrenDayNextItem()
{
	gMessageRouter->Post(Message::CheatChildrenDayNextItem);
}

void PVZCheats::CheatShowPlantID(bool i_enabled)
{
	gLawnApp->m_bShowPlantID = i_enabled;
}

void PVZCheats::CheatPauseButton()
{
	gLawnApp->DoNewOptions(true, false);
}

void PVZCheats::CheatUIDebug(bool i_enabled)
{
	gUIDebug = i_enabled;
}

void PVZCheats::CheatSetSpawnZombieLevel(float i_float)
{
	cheat_spawn_zombie_level = i_float;
}

void PVZCheats::CheatSetSpawnZombieRow(float i_float)
{
	cheat_spawn_zombie_row = i_float;
}

void PVZCheats::CheatKillAllZombies()
{
	gLawnApp->m_board->DestroyAllZombies();
}

void PVZCheats::CheatKillZomboss()
{
	gLawnApp->m_board->DestroyZomboss();
}

void PVZCheats::CheatCannonFailure()
{
	gLawnApp->m_board->EndCannonLevel();
}

void PVZCheats::CheatRandomPlants()
{
	gLawnApp->m_board->RandFillToCol(gLawnApp->m_board->m_gridSizeX);
}

void PVZCheats::CheatGive100Sun()
{
	gLawnApp->m_board->AddSunMoney(100);
}

void PVZCheats::CheatKillAllPlants()
{
	gLawnApp->m_board->DestroyAllPlants();
}

void PVZCheats::CheatZombieFailure()
{
	gLawnApp->m_board->TryTriggerPlayerLoss(OUTRO_FAILURE_ZOMBIES_ATE_YOUR_BRAINS);
}

void PVZCheats::CheatBoardPause()
{
	gMessageRouter->Post(Message::CheatPauseEnd);
}

void PVZCheats::ResetAchievements()
{
	Achievement::ResetAll();
}

void PVZCheats::CheatResetActivityTimes()
{
	LocalProfileSaveData::SetHeroPlantArmorflameIntroStatus(false);
}

void PVZCheats::CheatCrash()
{
	*(char*)NULL = 0;
}

void PVZCheats::CheatLogGroups()
{
	gLawnApp->LogGroupLoadCounts();
}

void PVZCheats::CheatLuaExecute()
{
	gLawnApp->TestLuaExecute();
}

void PVZCheats::CheatLotteryResultUI()
{
	gGameStateMgr->ShowActiveCenter(GAMETRANSITION_QuickSpiral, GAMETRANSITION_QuickSpiral);
}

void PVZCheats::TestBonusUI()
{
	gLawnApp->ShowBonus(1002, 1);
}

void PVZCheats::TestNoNetwork()
{
	gLawnApp->ShowNetworkError();
}

void PVZCheats::ShowLostNetActivityUI()
{
	gLawnApp->ShowLostNetActivityUI();
}

void PVZCheats::ShowCBTutorial()
{
	gLawnApp->ShowCBTutorialUI();
}

void PVZCheats::ShowGeilivableLottery()
{
	gLawnApp->ShowGeilivableLottery(true);
}

void PVZCheats::ShowTransGenosis()
{
	gLawnApp->ShowTransGenosisUI(true);
}

void PVZCheats::CheatRollPiece()
{
	gMessageRouter->Post(Message::RefreshCurrentPlantList);
}

void PVZCheats::CheatLevelEditorStatueMaze()
{
	LevelEditorStatueMaze::ShowDialog();
}

void PVZCheats::TestRichmanGuessGame()
{
	GuessGamePanel::ShowDialog();
}

void PVZCheats::CheatUIEditor()
{
	UIEditor::ShowDialog();
}

void PVZCheats::CheatDebugCheck()
{
	DebugCheckUI::ShowDialog();
}

void PVZCheats::CheatTest20013()
{
	UIPennyGiftBox::ShowDialog();
}

void PVZCheats::CheatFishingEditor(bool i_enabled)
{
	if (i_enabled)
	{
		FishingModuleEditor::ShowDialog();
	}
	else
	{
		FishingModuleEditor::CloseDialog();
	}
}

void PVZCheats::CheatAdd10Components()
{
	gNewPVPMgr->TryTriggerZombieUpgrade(2);
}

void PVZCheats::CheatDangerRoom()
{
	gDangerRoomMgr->ShowMainDialog();
}

void PVZCheats::CheatSaveProfile()
{
	ProfileMgr::GetInstance().SaveAsAutoName();
}

void PVZCheats::CheatLoadiCloud()
{
	ProfileMgr::GetInstance().SyncProfileFromServer();
}

void PVZCheats::CheatAdBox()
{
	NostalgiaAchievementDialogManager::GetInstance().NostalgiaAchievementFinish(NULL);
}

void PVZCheats::CheatArtifact()
{
	ArtifactMgr::GetInstance().RequestTriggerArtifact();
}

void PVZCheats::TestArtifactWind()
{
	ArtifactMgr::GetInstance().CheatTestField(id_artifact_wind);
}

void PVZCheats::TestArtifactLightning()
{
	ArtifactMgr::GetInstance().CheatTestField(id_artifact_lightning);
}

void PVZCheats::TestArtifactVase()
{
	ArtifactMgr::GetInstance().CheatTestField(id_artifact_vase);
}

void PVZCheats::TestArtifactCure()
{
	ArtifactMgr::GetInstance().CheatTestField(id_artifact_cure);
}

void PVZCheats::CheatClearUUID()
{
	IdentifierMgr::GetInstance().ResetKeychain();
}

void PVZCheats::CheatSkipAllTutorials()
{
	TutorialMgr::GetInstance().CompleteAllTutorials2();
}

void PVZCheats::CheatResetAllTutorials()
{
	TutorialMgr::GetInstance().ResetAllTutorials();
}

void PVZCheats::CheatDoSyncProfile()
{
	NetworkProfileMgr::GetInstance().DoSync();
}

void PVZCheats::CheatLoadPackageNetwork()
{
	PVZPackageNetworkManager::GetInstance().LoadPackageFile();
}

void PVZCheats::CleanPackageNetwork()
{
	PVZPackageNetworkManager::GetInstance().CleanPackageCache();
}

void PVZCheats::CheatArenaEndingUI()
{
}

void PVZCheats::CheatDropListChallenge()
{
}

void PVZCheats::CheatTestWechatShare()
{
}

void PVZCheats::PusherRegister()
{
}

void PVZCheats::PusherShowInfo()
{
}

void PVZCheats::setStaminaTo1()
{
}

extern std::vector<float> cheat_zombie_resistence_value;
void checkResistenceZombie();

void PVZCheats::CheatAdd50NationalMat()
{
	gLawnApp->SetFPS(true);
}

void PVZCheats::CheatArenaBattle()
{
	PVPManager::GetInstancePtr()->SetCurrentPVPType(Arena_PVP);
	PVPManager::GetInstancePtr()->RequestGetPlayerProfile(0, 1);
}

void PVZCheats::CheatArenaOccupy1()
{
	PVPManager::GetInstancePtr()->SetCurrentPVPType(Arena_Special);
	PVPManager::GetInstancePtr()->RequestGetPlayerProfile(20055, 2);
}

void PVZCheats::CheatArenaEditPlant()
{
	PVPManager::GetInstancePtr()->SetCurrentPVPType(Arena_PVP);
	PVPManager::GetInstancePtr()->RequestGetEditPlant(0, 0, 1);
}

void PVZCheats::CheatArenaEditOccupyPlant1()
{
	PVPManager::GetInstancePtr()->SetCurrentPVPType(Arena_Special);
	PVPManager::GetInstancePtr()->RequestGetEditPlant(0, 20055, 2);
}

void PVZCheats::CheatPVPPing(bool i_enabled)
{
	PVPManager::GetInstancePtr()->m_PingDisabled = i_enabled;
}

void PVZCheats::CheatProfileReset()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		ProfileUtils::DeleteAndRecreatePlayerInfo(ProfileMgr::GetInstance().GetCurrentProfile());
	}
}

void PVZCheats::CheatSetSpawnZombieResistence(int i_type, float i_value)
{
	cheat_zombie_resistence_value[i_type] = i_value;
	checkResistenceZombie();
}

void PVZCheats::CheatToggleWorldMapEditor(bool i_enabled)
{
	gLawnApp->GetWorldMap()->SetEditorEnabled(i_enabled);
}

void PVZCheats::CheatIgnoreTutorialInput()
{
	gLawnApp->GetWorldMap()->KillTutorialInput();
}

void PVZCheats::ShowLottery()
{
	gLawnApp->GetWorldMap()->SwitchToLottery();
}

void PVZCheats::CheatAdd10000000Coins()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->AddCoins(10000000);
	}
}

void PVZCheats::Subtract10000000Coins()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SubtractCoins(10000000);
	}
}

void PVZCheats::CheatAdd10000Gems()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->AddGems(10000, false);
	}
}

void PVZCheats::CheatAdd1000Stones()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->AddStones(1000);
	}
}

void PVZCheats::CheatSubtract1000Stones()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SubtractStones(1000);
	}
}

void PVZCheats::CheatAdd100Leafs()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ChangeLeafs(100);
	}
}

void PVZCheats::CheatSubtract100Leafs()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ChangeLeafs(-100);
	}
}

void PVZCheats::ClearLotteryInfo()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ClearGLInfo();
	}
}

void PVZCheats::ResetBossFight()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetTodayBossFightCompleted(false);
	}
}

void PVZCheats::CheatResetRechargeGift()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ResetRechargeGiftTimes();
	}
}

void PVZCheats::ResetLostNetActivity()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ClearLostNetActivityRecord();
	}
}

void PVZCheats::ClearDailyPopLimit()
{
	ProfileMgr::GetInstance().GetCurrentProfile()->m_nextdayPopGameStart.clear();
}

void PVZCheats::CheatAddX()
{
	gCheat_X += 1.0f;
	Sexy::OutputDebugStrF("gCheat_X:[%f] \n", gCheat_X);
}

void PVZCheats::CheatSubtractX()
{
	gCheat_X -= 1.0f;
	Sexy::OutputDebugStrF("gCheat_X:[%f] \n", gCheat_X);
}

void PVZCheats::CheatAddY()
{
	gCheat_Y += 1.0f;
	Sexy::OutputDebugStrF("gCheat_Y:[%f] \n", gCheat_Y);
}

void PVZCheats::CheatSubtractY()
{
	gCheat_Y -= 1.0f;
	Sexy::OutputDebugStrF("gCheat_Y:[%f] \n", gCheat_Y);
}

void PVZCheats::CheatBoardDebugMode()
{
	Board* board = gLawnApp->m_board;
	board->m_debugTextMode = (DebugTextMode)(board->m_debugTextMode + 1);
	if (board->m_debugTextMode >= DEBUG_TEXT_END)
	{
		board->m_debugTextMode = DEBUG_TEXT_NONE;
	}
}

void PVZCheats::CheatDrawTextRects(bool i_enabled)
{
	Sexy::PrimeText::Instance()->SetDebugDrawRects(i_enabled);
}

void PVZCheats::CheatDrawGraphicsInfo(bool i_enabled)
{
	Sexy::AndroidAppDriver* driver = (Sexy::AndroidAppDriver*)gSexyAppBase->mAppDriver;
	if (driver)
	{
		driver->mDebugOverlayGraphics = i_enabled;
	}
}

void PVZCheats::CheatFreeze(bool i_enabled)
{
	gTimeMgr->Pause(i_enabled);
}

void PVZCheats::CheatFrameStep()
{
	gTimeMgr->SetPauseAfterUpdate(true);
}

void PVZCheats::CheatGiveLotsOfSun()
{
	gLawnApp->m_board->AddSunMoney(999999);
}

void PVZCheats::CheatSaveiCloud()
{
	ProfileMgr::GetInstance().Save();
}

void PVZCheats::CheatSubtract10Components()
{
	gNewPVPMgr->TryAddZombie(60, 2);
}

void PVZCheats::GetServerTime()
{
	ServerTime::Instance()->GetServerTimeFromNet(NULL, false);
}

void PVZCheats::CheatUnlockLevels()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		ProfileUtils::CompleteAllLevels(true, ProfileMgr::GetInstance().GetCurrentProfile());
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap)
		{
			worldMap->OnUnlockAllLevels();
		}
	}
}

void PVZCheats::CheatGenerateLocalUUID()
{
	IdentifierMgr::GetInstance().GenerateLocalUUID();
}

void PVZCheats::CheatAddStar()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		ProfileMgr::GetInstance().GetCurrentProfile()->AddStars(10);
	}
}

void PVZCheats::CheatRemoveStar()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		if (ProfileMgr::GetInstance().GetCurrentProfile()->GetNumStars() > 0)
		{
			ProfileMgr::GetInstance().GetCurrentProfile()->SubtractStars(3);
		}
	}
}

void PVZCheats::CheatSpawnMapYeti()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		ProfileMgr::GetInstance().GetCurrentProfile()->UnlockGameFeature(FEATURE_TREASURE_YETI);
	}
}

void PVZCheats::SkipAdventureTutorial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetActiveTutorial(TUTORIAL_PLANTADVENTURE_INTRO);
		profile->CompleteTutorial(TUTORIAL_PLANTADVENTURE_INTRO);
		profile->SAVE_PROFILE();
	}
}

void PVZCheats::ResetAdventureTutorial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ResetTutorialProgress((MapTutorialState)78);
		profile->SAVE_PROFILE();
	}
}

void PVZCheats::ResetCBTutorial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ResetTutorialProgress(TUTORIAL_COBCANNON);
		profile->SAVE_PROFILE();
	}
}

void PVZCheats::ResetWorldCupInfo()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->GetWorldCupInfo().clear();
		profile->SAVE_PROFILE();
	}
}

void PVZCheats::Add10Hammers()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetGoldenEggHammers(profile->GetGoldenEggHammers() + 10);
	}
}

void PVZCheats::ResetDailyAccessory()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ForceRefreshChristmasAccessoryInfo();
	}
	NetworkMgr::Instance()->GetNewNetWorkProcess()->ICloudRequestGetAccessoryStat(2);
}

void PVZCheats::ResetGoldenEgg()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->ForceRefreshGoldenEggInfo();
	}
	NetworkMgr::Instance()->GetNewNetWorkProcess()->ICloudRequestGetGoldenEggStat(2);
}

void PVZCheats::CheatTestNewNetworkFunc()
{
	NetworkMgr::Instance()->GetNewNetWorkProcess()->RequestRanks();
}

void PVZCheats::CheatSubtract10000Gems()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SubtractGems(10000);
	}
}

void PVZCheats::CheatForceLoadData()
{
	if (gGameStateMgr->GetState() == 4)
	{
		gMessageRouter->Post(Message::ForceReloadData);
	}
}

void PVZCheats::CheatEasyPlanting(bool i_enabled)
{
	if (i_enabled)
	{
		gMessageRouter->Post(Message::FreeplantingCheatEnabled);
	}
	else
	{
		gMessageRouter->Post(Message::FreeplantingCheatDisabled);
	}
}

void PVZCheats::CheatDoStopAllRoller()
{
	RenaiModule* module = gLawnApp->m_board->GetLevelModuleByClass<RenaiModule>();
	if (module)
	{
		module->StopRollers();
	}
}

void PVZCheats::CheatTreasureChoose(bool i_enabled)
{
	if (i_enabled)
	{
		gLawnApp->m_iTreasureChoose = 0;
	}
	else
	{
		gLawnApp->m_iTreasureChoose = -1;
	}
}

void PVZCheats::CloseGameMask()
{
	if (gLawnApp)
	{
		gLawnApp->KillGameMaskUI();
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap)
		{
			worldMap->SetUserInputEnabled(true);
		}
	}
}

void PVZCheats::ClosePVZDialog()
{
	if (gLawnApp)
	{
		gLawnApp->KillPVZ2Dialog();
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap)
		{
			worldMap->SetUserInputEnabled(true);
		}
	}
}

void PVZCheats::CheatAdd100WhiteSpecial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetMaterialNum(id_mat_nutrient_0, profile->GetMaterialNum(id_mat_nutrient_0) + 100);
	}
}

void PVZCheats::CheatAdd100GreenSpecial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetMaterialNum(id_mat_nutrient_1, profile->GetMaterialNum(id_mat_nutrient_1) + 100);
	}
}

void PVZCheats::CheatAdd100BlueSpecial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetMaterialNum(id_mat_nutrient_2, profile->GetMaterialNum(id_mat_nutrient_2) + 100);
	}
}

void PVZCheats::CheatAdd100PurpleSpecial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetMaterialNum(id_mat_nutrient_3, profile->GetMaterialNum(id_mat_nutrient_3) + 100);
	}
}

void PVZCheats::CheatAdd100OrangeSpecial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->SetMaterialNum(id_mat_nutrient_4, profile->GetMaterialNum(id_mat_nutrient_4) + 100);
	}
}

void PVZCheats::TestRichmanEvent0()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(0);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(0);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent1()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(1);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(1);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent2()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(2);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(2);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent3()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(3);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(3);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent4()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(4);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(4);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent5()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(5);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(5);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent6()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(6);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(6);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent7()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(7);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(7);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent8()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(8);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(8);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent9()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(9);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(9);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent10()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(10);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(10);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent11()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(11);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(11);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent12()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(12);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(12);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent13()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(13);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(13);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent14()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(14);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(14);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent15()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(15);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(15);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent16()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(16);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(16);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent17()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(17);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(17);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent18()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(18);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(18);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent19()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(19);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(19);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent20()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(20);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(20);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent21()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(21);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(21);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent22()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(22);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(22);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::TestRichmanEvent23()
{
	RichmanTileEventBase* event = RichmanTileEventManager::GetInstance().GetTileEvent(23);
	RichmanTileEventManager::GetInstance().SetCurrentIndex(23);
	if (event)
	{
		event->ExecuteEvent();
	}
}

void PVZCheats::CheatReloadProfile()
{
	gGameStateMgr->ShowMainMenu();
	ProfileMgr::GetInstance().LoadAndSetProfile(ProfileMgr::GetInstance().GetCurrentProfile()->GetName());
}

void PVZCheats::CheatLoseAllSun()
{
	int sun = gLawnApp->m_board->m_sunCurrency;
	gLawnApp->m_board->m_sunCurrency -= sun;
	int newSun = gLawnApp->m_board->m_sunCurrency;
	gMessageRouter->Post(Message::SunChanged, newSun);
	gMessageRouter->Post(Message::SunSpent, sun);
}

void PVZCheats::CheatSaveLoad()
{
	if (gLawnApp->m_board && gLawnApp->m_board->CanSaveGameState() && SaveGameMgr::GetInstance().TrySaveGame(false))
	{
		gLawnApp->m_board->EndLevel();
		gLawnApp->m_board->m_boardResult = BOARDRESULT_CHEAT;
		SaveGameMgr::GetInstance().TryLoadGame(false);
	}
}

void PVZCheats::CheatShowDailysignWith4399()
{
	Cpp2Lua("OpenDinosaurDanger");
}

void PVZCheats::CheatForceOpenBossChallenge(bool i_value)
{
	CheatManager::GetInstancePtr()->SetToggleValue("OpenBossChallenge", i_value);
}

void PVZCheats::CheatTestDailysignWith4399(bool i_enabled)
{
	CheatManager::GetInstancePtr()->SetToggleValue("TestDailysignWith4399", i_enabled);
}

void PVZCheats::EnableLottery(bool i_enabled)
{
	CheatManager::GetInstancePtr()->SetToggleValue("EnableLottery", i_enabled);
}

void PVZCheats::PopUpDisabled(bool i_disabled)
{
	CheatManager::GetInstancePtr()->SetToggleValue("PopUpDisabled", i_disabled);
}

void PVZCheats::CheatSandboxCowboy()
{
	gLawnApp->GetWorldMap()->LoadSandboxLevel("sandboxcowboy");
}

void PVZCheats::CheatSandboxEgypt()
{
	gLawnApp->GetWorldMap()->LoadSandboxLevel("sandboxegypt");
}

void PVZCheats::CheatSandboxFuture()
{
	gLawnApp->GetWorldMap()->LoadSandboxLevel("sandboxfuture");
}

void PVZCheats::CheatSandboxPirate()
{
	gLawnApp->GetWorldMap()->LoadSandboxLevel("sandboxpirate");
}

void PVZCheats::CheatLose100Sun()
{
	int sun = std::min((int)gLawnApp->m_board->m_sunCurrency, 100);
	gLawnApp->m_board->m_sunCurrency -= sun;
	int newSun = gLawnApp->m_board->m_sunCurrency;
	gMessageRouter->Post(Message::SunChanged, newSun);
	gMessageRouter->Post(Message::SunSpent, sun);
}

void PVZCheats::CheatAccessoryPreview()
{
	PlantTypePtr plantType = ObjectTypeDirectory<PlantType>::GetInstancePtr()->GetTypeFromTypeName("sunflower");
	gLawnApp->ShowPlantAccessoryUI(2, plantType);
}

void PVZCheats::CheatSpawnFlagZombie()
{
	ZombieTypePtr zombieType = gLawnApp->m_board->GetStage()->GetFlagZombieType();
	if (zombieType)
	{
		Zombie* zombie = gLawnApp->m_board->CheatAddZombie(zombieType);
		zombie->SetIsFlagZombie(true);
	}
}

void PVZCheats::CheatArenaAwakenWidget()
{
	ObjectTypeDescriptorPtr plantType = gPlantTypeMgr->GetTypeFromIndex(0);
	gLawnApp->ShowAwakenWidget(plantType);
}

void PVZCheats::CheatPVPTutorial(bool i_enabled)
{
	PlayerInfo* player = ProfileUtils::Profile();
	if (i_enabled)
	{
		if (!player->PlayerHasCompletedTutorial(TUTORIAL_MAP_PVP_INTRO))
		{
			player->SetActiveTutorial(TUTORIAL_MAP_PVP_INTRO);
			player->CompleteTutorial(TUTORIAL_MAP_PVP_INTRO);
		}
		player->SetPVPTutorialState(PVPTUTORIAL_FINISH);
	}
	else if (player->PlayerHasCompletedTutorial(TUTORIAL_MAP_PVP_INTRO))
	{
		player->SetPVPTutorialState(PVPTUTORIAL_STARTPVP);
	}
}

void PVZCheats::CheatAutoTest(bool i_enable)
{
	if (i_enable)
		gCheatUI->SetVisible(false);
	gAutoTestMgr->setAutoTestEnable("AutoTestAllLevel", i_enable);
}

void PVZCheats::CheatPVZTest(bool i_enable)
{
	if (i_enable)
		gCheatUI->SetVisible(false);
	gAutoTestMgr->setAutoTestEnable("PVZTest", i_enable);
}

void PVZCheats::CheatAutoTestUnlockLevel(bool i_enable)
{
	if (i_enable)
		gCheatUI->SetVisible(false);
	gAutoTestMgr->setAutoTestEnable("AutoTestUnlockLevel", i_enable);
}

void PVZCheats::CheatAutoTestPlantLevelUp(bool i_enable)
{
	if (i_enable)
		gCheatUI->SetVisible(false);
	gAutoTestMgr->setAutoTestEnable("AutoTestPlantLevelUp", i_enable);
}

void PVZCheats::EasyAdventure(bool i_enabled)
{
	CheatManager::GetInstancePtr()->SetToggleValue("EasyAdventure", i_enabled);
	gMessageRouter->Post(Message::RefreshAdventureEditor);
}

void PVZCheats::CheatSpawnNextWave()
{
	WaveGenerator* waveGenerator = gLawnApp->m_board->GetWaveGenerator();
	if (waveGenerator)
	{
		if (waveGenerator->GetHugeWaveTime() < PVZ_EOT())
			waveGenerator->SetHugeWaveTime(PVZ_T());
		else
			waveGenerator->SpawnNextWaveIn(0.1f);
	}
	WaveManager* waveManager = gLawnApp->m_board->GetWaveManager();
	if (waveManager)
		waveManager->ForceSpawnWave();
}

void PVZCheats::updatePropertySheet()
{
	gLawnApp->m_networkTableManager.Watch("PropertySheets.json", PVZDB::TABLE_PROPERTYSHEETS, false, false);
	gLawnApp->CheckForNetworkContentChanges();
}

void PVZCheats::CheatFastMotion(bool i_enabled)
{
	if (i_enabled)
		CheatManager::GetInstancePtr()->SetToggleValue("SlowMotion", false);
	gTimeMgr->SetTimeScale(i_enabled ? 2.0f : 1.0f);
}

void PVZCheats::CheatSlowMotion(bool i_enabled)
{
	if (i_enabled)
		CheatManager::GetInstancePtr()->SetToggleValue("FastMotion", false);
	gTimeMgr->SetTimeScale(i_enabled ? 0.5f : 1.0f);
}

void PVZCheats::CheatArenaPlant1()
{
	gLawnApp->m_arenaType = TYPE_1;
	std::string levelName = "arena_plant_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatArenaPlant2()
{
	gLawnApp->m_arenaType = TYPE_2;
	std::string levelName = "arena_plant_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatArenaPlant3()
{
	gLawnApp->m_arenaType = TYPE_3;
	std::string levelName = "arena_plant_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatArenaBattle1()
{
	gLawnApp->m_arenaType = TYPE_1;
	std::string levelName = "arena_battle_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatArenaBattle2()
{
	gLawnApp->m_arenaType = TYPE_2;
	std::string levelName = "arena_battle_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatArenaBattle3()
{
	gLawnApp->m_arenaType = TYPE_3;
	std::string levelName = "arena_battle_test";
	gGameStateMgr->StartLevel(sEmptyWorld, levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
}

void PVZCheats::CheatSpawnBasicZombie()
{
	ZombieTypePtr zombieType = gLawnApp->m_board->GetStage()->GetBasicZombieType();
	if (zombieType)
		gLawnApp->m_board->CheatAddZombie(zombieType);
}

void PVZCheats::CheatSpawnArmor1Zombie()
{
	ZombieTypePtr zombieType = gLawnApp->m_board->GetStage()->GetArmor1ZombieType();
	if (zombieType)
		gLawnApp->m_board->CheatAddZombie(zombieType);
}

void PVZCheats::CheatSpawnArmor2Zombie()
{
	ZombieTypePtr zombieType = gLawnApp->m_board->GetStage()->GetArmor2ZombieType();
	if (zombieType)
		gLawnApp->m_board->CheatAddZombie(zombieType);
}

void PVZCheats::CheatReloadLevel()
{
	Board* board = gLawnApp->m_board;
	const std::string& levelName = board->GetLevel();
	if (board->GetLevelIsHard())
		PVZLevelNetworkManager::GetInstance().LoadLevel(LevelUtils::GetInstance().GetHardLevelName(levelName));
	else
		PVZLevelNetworkManager::GetInstance().LoadLevel(levelName);
}

void PVZCheats::CheatShamefulFailure()
{
	if (gLawnApp->m_board->TryTriggerPlayerLoss(OUTRO_FAILURE_FADE_WITH_MESSAGE))
		gLawnApp->m_board->GetOutroModule<FadeOutOutroModule>()->SetMessage(L"S");
}

void PVZCheats::SetLevelPackageTime1()
{
	time_t now = gLawnApp->GetRealServerTime();
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	std::string worldName = gLawnApp->GetWorldMap()->GetCurrentWorld()->m_worldName;
	player->SetWorldLevelPackageStartTime(worldName, 0, now);
	player->SAVE_PROFILE();
}

void PVZCheats::SetLevelPackageTime2()
{
	time_t now = gLawnApp->GetRealServerTime();
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	std::string worldName = gLawnApp->GetWorldMap()->GetCurrentWorld()->m_worldName;
	player->SetWorldLevelPackageStartTime(worldName, 1, now + SECONDS_PER_DAY);
	player->SAVE_PROFILE();
}

void PVZCheats::SetLevelPackageTime3()
{
	time_t now = gLawnApp->GetRealServerTime();
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	std::string worldName = gLawnApp->GetWorldMap()->GetCurrentWorld()->m_worldName;
	player->SetWorldLevelPackageStartTime(worldName, 2, now + 2 * SECONDS_PER_DAY);
	player->SAVE_PROFILE();
}

void PVZCheats::CheatUnlockGenes()
{
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	const std::map<std::string, int>& genes = GeneMapper::GetInstance().GetMap();
	for (std::map<std::string, int>::const_iterator it = genes.begin(); it != genes.end(); ++it)
	{
		PlantGeneInfo info;
		info.GeneID = it->second;
		info.Level = 10;
		player->SetPlantGeneInfo(info);
	}
}

void PVZCheats::CheatStartMowers()
{
	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_BOARDENTITIES); it; ++it)
	{
		LawnMower* mower = Sexy::RtWeakPtr<Sexy::RtObject>(*it)->Cast<LawnMower>();
		if (mower)
			mower->StartMower();
	}
}

void PVZCheats::CheatProfileMapConversion()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		std::wstring name = player->GetName();
		PlayerInfo* newPlayer = ProfileMgr::GetInstance().DuplicateProfile(player, name + L"_").operator->();
		ProfileUtils::ConvertOldProfileToNewMap(newPlayer);
	}
}

void PVZCheats::CheatDropList()
{
	if (!gLawnApp->GetActivityConfig())
		return;
	FestivalGameMode mode = FestivalManager::GetInstance().GetCurFestivalGameMode();
	FestivalGameLevel level = FestivalManager::GetInstance().GetCurFestivalGameLevel();
	std::string dropName;
	std::vector<std::string> plants;
	std::set<std::string> plantSet;
	gLawnApp->GetActivityConfig()->GetGetWeeklyGameModesPlantArray(mode, level, eArrayType_Normal, plants);
	for (size_t i = 0; i < plants.size(); i++)
	{
		if (!plants[i].empty())
			plantSet.insert(plants[i]);
	}
	gLawnApp->GetActivityConfig()->GetGetWeeklyGameModesPlantArray(mode, level, eArrayType_Few, plants);
	for (size_t i = 0; i < plants.size(); i++)
	{
		if (!plants[i].empty())
			plantSet.insert(plants[i]);
	}
	gLawnApp->GetActivityConfig()->GetGetWeeklyGameModesPlantArray(mode, level, eArrayType_Rare, plants);
	for (size_t i = 0; i < plants.size(); i++)
	{
		if (!plants[i].empty())
			plantSet.insert(plants[i]);
	}
	SexyVector3 pos(20.0f, 100.0f, 0.0f);
	for (std::set<std::string>::iterator it = plantSet.begin(); it != plantSet.end(); ++it)
	{
		dropName = GetDropItemNameByPlantName(*it);
		if (!dropName.empty())
		{
			gLawnApp->m_board->AddCollectableWithDefaultMotion(dropName, pos);
			pos.y += 100.0f;
			if (pos.y >= 490.0f)
			{
				pos.x += 100.0f;
				pos.y = 100.0f;
			}
		}
	}
}

void PVZCheats::CheatFinishLevel()
{
	Board* board = gLawnApp->m_board;
	if (board->GetState() != BOARDSTATE_TUTORIAL && board->GetState() != BOARDSTATE_PLAYING_LEVEL)
	{
		Sexy::OutputDebugStrF("*** Can't complete level until actual gameplay state!\n");
		return;
	}
	gLawnApp->GetNarrationSystem()->ForceEndNarrative();
	if (PVZ1ModeUtils::IsPlayingPVZ1Level())
	{
		PVZ1ModeNetworkMgr::GetInstancePtr()->SetLevelEnd(true);
		PVZ1ModeNetworkMgr::GetInstancePtr()->SetCheatWin(true);
		gMessageRouter->Broadcast(Message::GameplayWinConditionMet);
	}
	if (PVZ2UnchartedModeUtils::IsPlayingPVZ2UnchartedModeLevel())
		gUnchartedModeNetworkMgr->SetLevelEnd(true);
	gLawnApp->m_board->PlayerWon();
}

void PVZCheats::CheatBreakAllVases()
{
	VaseBreakerModule* vaseBreaker = gLawnApp->m_board->GetLevelModuleByClass<VaseBreakerModule>();
	if (vaseBreaker)
	{
		for (RtWeakPtr<GridItemVase> vase : vaseBreaker->GetVases())
			vase->BreakVase();
	}
}

void PVZCheats::CheatKillAllZombiesWithDrops()
{
	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_ZOMBIES); it; ++it)
	{
		ZombiePtr zombie = *it;
		zombie->chooseDeathState(DamageInfo());
	}
}

void PVZCheats::updatePlantAndZombie()
{
	gLawnApp->m_networkTableManager.Watch("PlantTypes.json", PVZDB::TABLE_PLANTTYPES, false, false);
	gLawnApp->m_networkTableManager.Watch("ZombieTypes.json", PVZDB::TABLE_ZOMBIETYPES, false, false);
	gLawnApp->CheckForNetworkContentChanges();
}

void PVZCheats::CheatAddPlantPiece()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->SetNeedSave(false);
			const std::map<std::string, int>& plants = PlantNameMapper::GetInstance().GetMap();
			std::map<std::string, int>::const_iterator it;
			for (it = plants.begin(); it != plants.end(); ++it)
				player->AddPlantPieceCount(it->first, 10);
			player->SetNeedSave(true);
			player->SAVE_PROFILE();
		}
	}
}

void PVZCheats::CheatAddAvatarPiece()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->SetNeedSave(false);
			const std::map<std::string, int>& plants = PlantNameMapper::GetInstance().GetMap();
			std::map<std::string, int>::const_iterator it;
			for (it = plants.begin(); it != plants.end(); ++it)
				player->AddAvatarPieces(it->first, E_AVATAR_NORMAL);
			player->SetNeedSave(true);
			player->SAVE_PROFILE();
		}
	}
}

void PVZCheats::CheatShowPlantPieceCompletion()
{
	PlantPieceCompletionDlg* dialog = UISingletonDialog<PlantPieceCompletionDlg>::ShowDialog();
	if (dialog)
	{
		PlantTypePtr plantType = gPlantTypeMgr->GetTypeFromIndex(Rand(gPlantTypeMgr->GetCount()));
		while (!plantType->Enabled)
			plantType = gPlantTypeMgr->GetTypeFromIndex(Rand(gPlantTypeMgr->GetCount()));
		dialog->setPlantPiece(plantType, Rand(2) + 8);
	}
}

void PVZCheats::ClearLevelPackageTime()
{
	time_t now = gLawnApp->GetRealServerTime();
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	std::string worldName = gLawnApp->GetWorldMap()->GetCurrentWorld()->m_worldName;
	player->SetWorldLevelPackageStartTime(worldName, 0, 0);
	player->SetWorldLevelPackageStartTime(worldName, 1, 0);
	player->SetWorldLevelPackageStartTime(worldName, 2, 0);
	player->SAVE_PROFILE();
}

void PVZCheats::CheatCannonLevel1(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel2", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel3", false);
		ProfileMgr::GetInstance().GetCurrentProfile()->SetReconstructionLevel("skycity", ReconstructionType_Cannon, 1);
	}
}

void PVZCheats::CheatCannonLevel2(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel3", false);
		ProfileMgr::GetInstance().GetCurrentProfile()->SetReconstructionLevel("skycity", ReconstructionType_Cannon, 2);
	}
}

void PVZCheats::CheatCannonLevel3(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetCannonLevel2", false);
		ProfileMgr::GetInstance().GetCurrentProfile()->SetReconstructionLevel("skycity", ReconstructionType_Cannon, 3);
	}
}

void PVZCheats::updateDropSheet()
{
	gLawnApp->m_networkTableManager.Watch("DropItemGroups.json", PVZDB::TABLE_DROP_ITEM_GROUPS, false, false);
	gLawnApp->m_networkTableManager.Watch("DropItems.json", PVZDB::TABLE_DROP_ITEMS, false, false);
	gLawnApp->m_networkTableManager.Watch("PresentTypes.json", PVZDB::TABLE_PRESENTTYPES, false, false);
	gLawnApp->CheckForNetworkContentChanges();
}

void PVZCheats::PlaySurpriseAnim()
{
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		std::map<std::string, int> contents;
		contents["plant_piece_sunflower"] = 5;
		if (contents.size() > 0)
		{
			gLawnApp->ShowOpenSurpriseBoxUI("POPANIM_PLANTADVENTURE_OPENSURPRISE");
			gLawnApp->getSurpriseBoxOpenUI()->SetContentList(contents);
			gLawnApp->getSurpriseBoxOpenUI()->StartPlayingAnimation();
		}
	}
}

void PVZCheats::CheatPlantLevel1(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel2", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel3", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel4", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel5", false);
	}
}

void PVZCheats::CheatPlantLevel2(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel3", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel4", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel5", false);
	}
}

void PVZCheats::CheatPlantLevel3(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel2", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel4", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel5", false);
	}
}

void PVZCheats::CheatPlantLevel4(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel2", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel3", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel5", false);
	}
}

void PVZCheats::CheatPlantLevel5(bool i_enabled)
{
	if (i_enabled)
	{
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel1", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel2", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel3", false);
		CheatManager::GetInstancePtr()->SetToggleValue("SetPlantLevel4", false);
	}
}

void PVZCheats::CheatAddAccessoryPiece()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		MagentoCategoryPropsPtr store = Magento::GetStore("PvZ2 Accessories");
		for (int i = 0; i < store->Products.size(); i++)
		{
			MagentoProductPropsPtr product = store->Products[i];
			player->AddAccessoryPieceCount(std::string(product->ObjectItem), 10);
		}
	}
}

void PVZCheats::CheatSaveProfileInfo()
{
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	if (player)
	{
		std::string json;
		std::string md5;
		std::string summary;
		player->GetDeltaDataForServer(json, md5, summary);
		DebugLog::GetInstancePtr()->LogFile(std::to_string(player->GetProfileId()) + ".dat", "w", json);
	}
}

void PVZCheats::ShowSales()
{
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	if (player && !player->HasValidSales())
	{
		PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[SALES_REWARD_NO_VALID_SALES_TITLE]", L"[SALES_REWARD_NO_VALID_SALES]");
		dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
		return;
	}
	gLawnApp->ShowSalesUI();
}

void PVZCheats::CheatAddPlants()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			for (ObjectTypeDirectoryIterator<PlantType> it; it; ++it)
			{
				PlantTypePtr plantType = *it;
				if (!plantType->Enabled)
					continue;
				std::string typeName = plantType->TypeName;
				if (!plantType->GetProps())
					continue;
				const PlantPropertySheet* props = plantType->GetProps();
				if (typeName != "carrotmissile" && typeName != "smallChestnut" && typeName != "bashopult")
					player->UnlockPlant(typeName, true);
			}
		}
	}
}

void PVZCheats::TryNextSalesOUT()
{
	PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
	if (player)
	{
		player->TryNextSales(false);
		if (!player->HasValidSales())
		{
			PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[SALES_REWARD_NO_VALID_SALES_TITLE]", L"[SALES_REWARD_NO_VALID_SALES]");
			dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
		}
	}
}

void PVZCheats::CheatAddNewAvatarPiece()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_PLANTNEWAVATARS); it; ++it)
			{
				Sexy::RtWeakPtr<Sexy::RtObject> object = *it;
				if (object && object->IsA(PlantNewAvatar::StaticGetClass()))
				{
					RtWeakPtr<PlantNewAvatar> avatar = object;
					player->AddNewAvatarPieces(PlantNewAvatarPieceMapper::GetInstance().GetIdForName(avatar->NewAvatarName), 1);
				}
			}
		}
	}
}

void PVZCheats::TryNextSales()
{
	if (gLawnApp->IsSalesUIValid())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->TryNextSales(false);
			if (!player->HasValidSales())
			{
				PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[SALES_REWARD_NO_VALID_SALES_TITLE]", L"[SALES_REWARD_NO_VALID_SALES]");
				dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
				return;
			}
		}
		gLawnApp->GetSalesUI()->OnChangePlant();
	}
}

void PVZCheats::CheatCherryBombardment()
{
	for (int y = 1; y < gLawnApp->m_board->m_gridSizeY; y += 2)
	{
		for (int x = 1; x < gLawnApp->m_board->m_gridSizeX; x += 2)
		{
			PlantTypePtr plantType = gPlantTypeMgr->GetTypeFromTypeName("cherry_bomb");
			if (gLawnApp->m_board->CanPlantAt(Sexy::Point(x, y), plantType))
				gLawnApp->m_board->TestSpawnPlant(plantType->TypeName, x, y);
		}
	}
}

void PVZCheats::UnlockAllPlants()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->SetNeedSave(false);
			for (ObjectTypeDirectoryIterator<PlantType> it; it; ++it)
			{
				PlantTypePtr plantType = *it;
				if (!plantType->Enabled)
					continue;
				std::string typeName = plantType->TypeName;
				if (typeName != "carrotmissile" && typeName != "smallChestnut" && typeName != "bashopult" && !player->GetIsPlantUnlocked(typeName))
					player->UnlockPlant(typeName);
			}
			player->SetNeedSave(true);
			player->SAVE_PROFILE();
		}
	}
}

void PVZCheats::LockAllPlants()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->SetNeedSave(false);
			for (ObjectTypeDirectoryIterator<PlantType> it; it; ++it)
			{
				PlantTypePtr plantType = *it;
				if (!plantType->Enabled)
					continue;
				std::string typeName = plantType->TypeName;
				if ("peashooter" == typeName || "sunflower" == typeName || "wallnut" == typeName || "potatomine" == typeName)
					continue;
				if (typeName == "carrotmissile" || typeName == "smallChestnut" || typeName == "bashopult")
					continue;
				if (player->GetIsPlantUnlocked(typeName))
					player->LockPlant(typeName);
			}
			player->SetNeedSave(true);
			player->SAVE_PROFILE();
		}
	}
}

void PVZCheats::FakePurchaseSales()
{
	LawnApp* app = gLawnApp;
	if (app->IsSalesUIValid())
	{
		std::string skuId = app->GetSalesUI()->GetSkuId();
		MagentoProductPropsPtr product;
		for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_MAGENTO); it; ++it)
		{
			MagentoProductProps* props = Sexy::RtWeakPtr<Sexy::RtObject>(*it)->Cast<MagentoProductProps>();
			if (props && props->Sku == skuId)
			{
				product = *it;
				break;
			}
		}
		gMessageRouter->Post(Message::RechargeLogWithSalesUiReward, product);
		gMessageRouter->Post(Message::SetUpSalesBought);
	}
}

extern int k_resistence_zombie_col;
extern int k_resistence_zombie_row;
extern float k_resistence_zombie_hp;

void PVZCheats::SpawnResistenceZombie()
{
	CheatKillAllZombies();
	ZombieTypePtr zombieType = gZombieTypeMgr->GetTypeFromTypeName("roman");
	if (zombieType)
	{
		Zombie* zombie = gLawnApp->m_board->CheatAddZombie(zombieType, 2, true);
		zombie->SetPosition(SexyVector3(BoardTransforms::GridToBoardSpaceX(k_resistence_zombie_col), BoardTransforms::GridToBoardSpaceY(k_resistence_zombie_row), 0));
		zombie->SetCurrentLevel(1);
		zombie->SetMaxHitpoints(k_resistence_zombie_hp);
		zombie->Heal();
		zombie->ApplyCondition(ZCONDITION_Stunned, PVZ_EOT());
		zombie->ApplyCondition(ZCONDITION_New_PVP_Upgrade_Berserk, PVZ_EOT());
		for (int i = 0; i < cheat_zombie_resistence_value.size(); i++)
			zombie->SetCurrentResistenceValue((ZombieResistenceType)i, cheat_zombie_resistence_value[i]);
	}
}

void PVZCheats::CheatAddKeys()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->AddKeys("egypt", 1);
			player->AddKeys("pirate", 1);
			player->AddKeys("cowboy", 1);
			player->AddKeys("future", 1);
			player->AddKeys("dark", 1);
			player->AddKeys("beach", 1);
			player->AddKeys("iceage", 1);
			player->AddKeys("skycity", 1);
			player->AddKeys("lostcity", 1);
		}
	}
}

void PVZCheats::CheatRemoveKeys()
{
	if (ProfileMgr::GetInstance().HasValidProfile())
	{
		PlayerInfo* player = ProfileMgr::GetInstance().GetCurrentProfile();
		if (player)
		{
			player->SubtractKeys("egypt", 1);
			player->SubtractKeys("pirate", 1);
			player->SubtractKeys("cowboy", 1);
			player->SubtractKeys("future", 1);
			player->SubtractKeys("dark", 1);
			player->SubtractKeys("beach", 1);
			player->SubtractKeys("iceage", 1);
			player->SubtractKeys("skycity", 1);
			player->SubtractKeys("lostcity", 1);
		}
	}
}

void PVZCheats::CheatWallOfPlants()
{
	for (int y = 0; y < 10; y++)
	{
		for (int x = 0; x < 2; x++)
		{
			PlantTypePtr plantType = gPlantTypeMgr->GetTypeFromTypeName("sunflower");
			if (gLawnApp->m_board->CanPlantAt(Sexy::Point(x, y), plantType))
				gLawnApp->m_board->AddPlant(x, y, plantType);
		}
		for (int x = 2; x < 5; x++)
		{
			PlantTypePtr plantType = gPlantTypeMgr->GetTypeFromTypeName("peashooter");
			if (gLawnApp->m_board->CanPlantAt(Sexy::Point(x, y), plantType))
				gLawnApp->m_board->AddPlant(x, y, plantType);
		}
		for (int x = 5; x < 6; x++)
		{
			PlantTypePtr plantType = gPlantTypeMgr->GetTypeFromTypeName("wallnut");
			if (gLawnApp->m_board->CanPlantAt(Sexy::Point(x, y), plantType))
				gLawnApp->m_board->AddPlant(x, y, plantType);
		}
	}
}
