//
//  CustomLevelMgr.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "CustomLevelMgr.h"

#include "CustomLevelMgr.h"
#include "CustomLevelMgr.h"
#include "CustomLevelDataPacket.h"
#include "CustomLevelShop.h"
#include "CustomLevelTemplate.h"
#include "GameEventMgr.h"
#include "NetworkData.h"
#include "pcpEncrypty/PCPEncrypt.h"
#include "ProfileMgr.h"

int utf8_str_len(const std::string& i_str);
std::string utf8_substr(const std::string& i_str, unsigned int i_start, unsigned int i_len);

/////////////// Accessors ///////////////

int CustomLevelMgr::GetEvilDaveStartingSun()
{
	return CustomLevelMgr::GetStartingSun();
}

void CustomLevelMgr::SetTowerDefendPlantfood(int i_count)
{
}

const CustomLevelConfig* CustomLevelMgr::GetConfig() const
{
	return CustomLevelMgr::getConfig();
}

void CustomLevelMgr::SetEvilDaveStartingSun(int i_count)
{
	SetStartingSun(i_count);
}

bool CustomLevelMgr::IsLevelDownloaded(const std::string& i_localLevelID)
{
	return m_dataCreator.IsLevelDownload(i_localLevelID);
}

const CustomNetworkExtraData& CustomLevelMgr::GetExtraData()
{
	return m_activityExtraData;
}

CustomLevelNetworkWorldType CustomLevelMgr::GetWorldType()
{
	return m_currentLevelData.NetworkWorldType;
}

void CustomLevelMgr::SetLevelName(const std::string& i_levelName)
{
	m_currentLevelData.NetworkLevelName = i_levelName;
}

const std::string& CustomLevelMgr::GetLevelName()
{
	return m_currentLevelData.NetworkLevelName;
}

void CustomLevelMgr::SetTowerDefendStartingSun(int i_count)
{
	SetStartingSun(i_count);
}

int CustomLevelMgr::GetTowerDefendStartingSun()
{
	return m_currentLevelData.LevelParams.StartingSun;
}

void CustomLevelMgr::SetCanBuySunmoney(bool i_flag)
{
	m_currentLevelData.LevelParams.Encourage.BuySunmoney = i_flag;
}

bool CustomLevelMgr::GetCanBuySunmoney()
{
	return m_currentLevelData.LevelParams.Encourage.BuySunmoney;
}

void CustomLevelMgr::SetCanBuyPlantfood(bool i_flag)
{
	m_currentLevelData.LevelParams.Encourage.BuyPlantfood = i_flag;
}

bool CustomLevelMgr::GetCanBuyPlantfood()
{
	return m_currentLevelData.LevelParams.Encourage.BuyPlantfood;
}

void CustomLevelMgr::SetCanBuyMower(bool i_flag)
{
	m_currentLevelData.LevelParams.Encourage.BuyMower = i_flag;
}

bool CustomLevelMgr::GetCanBuyMower()
{
	return m_currentLevelData.LevelParams.Encourage.BuyMower;
}

int CustomLevelMgr::GetStartingSun()
{
	return m_currentLevelData.LevelParams.StartingSun;
}

void CustomLevelMgr::SetStartingSun(int i_count)
{
	m_currentLevelData.LevelParams.StartingSun = i_count;
}

CustomSeedBankType CustomLevelMgr::GetSeedBankType()
{
	return m_currentLevelData.LevelParams.SeedBankData.Type;
}

void CustomLevelMgr::SetSeedBankType(CustomSeedBankType i_type)
{
	m_currentLevelData.LevelParams.SeedBankData.Type = i_type;
}

void CustomLevelMgr::SetSeedBankGlobalLevel(int i_level)
{
	m_currentLevelData.LevelParams.SeedBankData.GlobalLevel = i_level;
}

int CustomLevelMgr::GetSeedBankGlobalLevel()
{
	return m_currentLevelData.LevelParams.SeedBankData.GlobalLevel;
}

const std::vector<std::string>& CustomLevelMgr::GetSeedBankPlantBlackList()
{
	return m_currentLevelData.LevelParams.SeedBankData.BlackList;
}

const std::vector<std::string>& CustomLevelMgr::GetPresetSeedBankPlants()
{
	return m_currentLevelData.LevelParams.SeedBankData.PresetList;
}

const std::vector<CustomConveyorData>& CustomLevelMgr::GetConveyorSeedBankPlants()
{
	return m_currentLevelData.LevelParams.SeedBankData.ConveyorList;
}

bool CustomLevelMgr::IsLastStandValid()
{
	return m_currentLevelData.LevelParams.Challenge.HasLastStand();
}

void CustomLevelMgr::SetLastStandStartingSun(int i_count)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.LastStand.StartingSun = i_count;
}

void CustomLevelMgr::SetLastStandPlantfood(int i_count)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.LastStand.StartingPlantfood = i_count;
}

int CustomLevelMgr::GetLastStandPlantfood()
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.LastStand.StartingPlantfood;
}

void CustomLevelMgr::SetEvilDavePlantDistance(float i_distance)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantDistance = i_distance;
}

float CustomLevelMgr::GetEvilDavePlantDistance()
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantDistance;
}

const std::string& CustomLevelMgr::GetStartingPlant()
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.StartingPlantType;
}

void CustomLevelMgr::SetExtraData(CustomNetworkExtraData& i_data)
{
	m_activityExtraData = i_data;
}

bool CustomLevelMgr::IsCustomLevel(const std::string& i_levelID)
{
	return i_levelID.find(m_creator.GetCustomLevelPrefix(), 0) != std::string::npos;
}

bool CustomLevelMgr::GetMoldGrid(int i_x, int i_y)
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.Molds.MoldGrids[i_y][i_x] == 1;
}

std::string CustomLevelMgr::GetPresetSeedBankPlant(int i_index)
{
	return m_currentLevelData.LevelParams.SeedBankData.PresetList[i_index];
}

CustomConveyorData CustomLevelMgr::GetConveyorSeedBankPlantData(int i_index)
{
	return m_currentLevelData.LevelParams.SeedBankData.ConveyorList[i_index];
}

int CustomLevelMgr::GetSetSize()
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos.size();
}

/////////////// Logic ///////////////

void CustomLevelMgr::InitModules(const CustomLevelWorldParams& i_g)
{
	initializeDefaultModules();
	CustomLevelMgr::initOtherModules(i_g);
}

void CustomLevelMgr::Reset()
{
	m_creator.Reset();
	ClearModules();
}

void CustomLevelMgr::ClearSeedBankPlantBlackList()
{
	m_currentLevelData.LevelParams.SeedBankData.BlackList.clear();
}

void CustomLevelMgr::AddStartingPlant(const std::string& i_typeName)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.StartingPlantType = i_typeName;
}

void CustomLevelMgr::UploadCurrentLevelData()
{
	RequestUploadLevelData(m_currentLevelData);
}

void CustomLevelMgr::UpdateMoldGrid(int i_x, int i_y, bool i_add)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.Molds.MoldGrids[i_y][i_x] = i_add;
}

bool CustomLevelMgr::CheckInTutorial()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (!profile)
		return false;
	int tutorial = profile->GetActiveTutorial();
	return tutorial == TUTORIAL_CUSTOM_LEVEL_CREATOR || tutorial == TUTORIAL_CUSTOM_LEVEL_PLAY;
}

void CustomLevelMgr::Update(float dt)
{
	if (CheckInTutorial())
	{
		if (m_skipTutorialTimer <= 0)
			return;
		m_skipTutorialTimer -= dt;
		if (m_skipTutorialTimer <= 0)
			CreateTutorialSkipMenu();
	}
}

void CustomLevelMgr::ResetFinishedLevel()
{
	m_currentLevelData.HasFinishedLevel = false;
	m_currentLevelData.HasUploaded = false;
}

void CustomLevelMgr::RecordFinishedLevel(pvztime_t i_playTime)
{
	if (m_currentLevelData.HasFinishedLevel)
		return;
	m_currentLevelData.HasFinishedLevel = true;
	m_currentLevelData.PlayTime = i_playTime;
	SaveCurrentLevel();
}

void CustomLevelMgr::SetVaseBreakerMinMaxColumn(int i_min, int i_max)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MinColumnIndex = i_min;
	m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MaxColumnIndex = i_max;
}

void CustomLevelMgr::GetVaseBreakerMinMaxColumn(int& i_min, int& i_max)
{
	i_min = m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MinColumnIndex;
	i_max = m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MaxColumnIndex;
}

int CustomLevelMgr::GetVaseBreakerCount()
{
	return (m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MaxColumnIndex - m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.MinColumnIndex + 1) * 5;
}

int CustomLevelMgr::GetFavouriteTotalCount()
{
	return m_favouriteLevelList.size();
}

void CustomLevelMgr::RequestDownloadLevelData(const std::string& i_serverUrl, int i_retries, bool i_save, bool i_self)
{
	m_downloadMgr.Fetch(i_retries, i_serverUrl, i_save, i_self);
}

void CustomLevelMgr::StartLoadedLevel()
{
	GenerateTemplateAndStart(m_currentLevelData, LEVELSOURCE_Arcade);
}

void CustomLevelMgr::RemoveLastStand()
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.LastStand.StartingPlantfood = -1;
}

const std::string& CustomLevelMgr::GetEvilDaveZombieTypeName(int i_index)
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.ZombieInfos[i_index];
}

const std::string& CustomLevelMgr::GetTowerDefendPresetSeedBankPlant(int i_index)
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.PresetPlantList[i_index];
}

void CustomLevelMgr::UpdateRails(int i_x, int i_y, bool i_add)
{
	if (i_add)
		UpdateRailInfo(m_currentLevelData.LevelParams.Elements.RailInfo.RailInfos, i_x, i_y);
	else
		RemoveRailInfo(m_currentLevelData.LevelParams.Elements.RailInfo.RailInfos, i_x, i_y);
}

int CustomLevelMgr::GetBlackHoleColumnEnd(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.BlackHole.ColNumPlantIsDragged;
}

void CustomLevelMgr::SetDinoRow(int i_waveIndex, int i_row)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.DinoRun.DinoRow = i_row;
}

int CustomLevelMgr::GetDinoRow(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.DinoRun.DinoRow;
}

float CustomLevelMgr::GetDinoTimeInterval(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.DinoRun.TimeInterval;
}

void CustomLevelMgr::SetDinoTimeInterval(int i_waveIndex, float i_time)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.DinoRun.TimeInterval = i_time;
}

int CustomLevelMgr::GetPortalColumn(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalColumn;
}

int CustomLevelMgr::GetPortalRow(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalRow;
}

const std::string& CustomLevelMgr::GetPortalType(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalType;
}

void CustomLevelMgr::SetPortalColumn(int i_waveIndex, int i_col)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalColumn = i_col;
}

void CustomLevelMgr::SetPortalRow(int i_waveIndex, int i_row)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalRow = i_row;
}

void CustomLevelMgr::SetPortalType(int i_waveIndex, const std::string& i_worldName)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalType = i_worldName;
}

int CustomLevelMgr::GetSandStormColumnEnd(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.ColumnEnd;
}

int CustomLevelMgr::GetSandStormColumnStart(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.ColumnStart;
}

int CustomLevelMgr::GetSandStormType(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Type;
}

void CustomLevelMgr::SetSandStormColumnEnd(int i_waveIndex, int i_colEnd)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.ColumnEnd = i_colEnd;
}

void CustomLevelMgr::SetSandStormColumnStart(int i_waveIndex, int i_colStart)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.ColumnStart = i_colStart;
}

void CustomLevelMgr::SetSandStormType(int i_waveIndex, int i_type)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Type = i_type;
}

int CustomLevelMgr::GetSpiderStormColumnStartEnd(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain.ColumnEnd;
}

int CustomLevelMgr::GetSpiderStormZombieCount(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain.SpiderCount;
}

void CustomLevelMgr::SetSpiderStormZombieCount(int i_waveIndex, int i_count)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain.SpiderCount = i_count;
}

int CustomLevelMgr::GetRaidingPartySwashbucklerCount(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.RaidingParty.SwashbucklerCount;
}

void CustomLevelMgr::SetRaidingPartySwashbucklerCount(int i_waveIndex, int i_count)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.RaidingParty.SwashbucklerCount = i_count;
}

int CustomLevelMgr::GetParachuteRainColumnEnd(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.ParachuteRain.ColumnEnd;
}

void CustomLevelMgr::SetParachuteRainColumnEnd(int i_waveIndex, int i_col)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.ParachuteRain.ColumnEnd = i_col;
}

void CustomLevelMgr::SetBlackHoleColumnEnd(int i_waveIndex, int i_col)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.BlackHole.ColNumPlantIsDragged = i_col;
}

int CustomLevelMgr::GetWaveAdditionalPlantfood(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].AdditionalPlantfood;
}

void CustomLevelMgr::SetWaveAdditionalPlantfood(int i_waveIndex, int i_num)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].AdditionalPlantfood = i_num;
}

bool CustomLevelMgr::IsWaveEventBlackHoleValid(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.BlackHole.ColNumPlantIsDragged != -1;
}

bool CustomLevelMgr::IsWaveEventDinoValid(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.DinoRun.DinoRow != -1;
}

bool CustomLevelMgr::IsWaveEventParachuteRainValid(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.ParachuteRain.ColumnEnd != -1;
}

bool CustomLevelMgr::IsWaveEventRaidingPartyValid(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.RaidingParty.SwashbucklerCount != -1;
}

bool CustomLevelMgr::IsWaveEventSpiderStormValid(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain.SpiderCount != 0;
}

bool CustomLevelMgr::IsWaveEventPortalValid(int i_waveIndex)
{
	return !m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.Portal.PortalType.empty();
}

void CustomLevelMgr::RemoveWaveEventSpiderStorm(int i_waveIndex)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain.SpiderCount = 0;
}

void CustomLevelMgr::SetSpiderStormColumnStartEnd(int i_waveIndex, int i_col)
{
	CustomWaveEventSpiderRain& event = m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SpiderRain;
	event.ColumnEnd = i_col;
	event.ColumnStart = i_col;
}

void CustomLevelMgr::SetSingleHandedWavePlantfood(int i_waveIndex, bool i_plantfood)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].HasPlantfood = i_plantfood;
}

bool CustomLevelMgr::GetSingleHandedWavePlantfood(int i_waveIndex)
{
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].HasPlantfood;
}

CustomWaveZombie CustomLevelMgr::GetWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Zombies[index];
}

bool CustomLevelMgr::UpdateWaveZombie(int i_waveIndex, int i_row, int i_col, int i_level)
{
	int index = i_row * 3 + i_col;
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Zombies[index].Level = i_level;
	return true;
}

SingleHandedWaveZombie CustomLevelMgr::GetSingleHandedWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].Zombies[index];
}

std::string CustomLevelMgr::GetWaveEventSandStormZombie(int i_waveIndex, int i_index)
{
	return m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Zombies[i_index];
}

TowerDefendWaveZombie CustomLevelMgr::GetTowerDefendWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	return m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.WaveData.Waves[i_waveIndex].Zombies[index];
}

void CustomLevelMgr::AddWaveEventSandStorm(int i_waveIndex, int i_index, const std::string& i_typeName)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Zombies[i_index] = i_typeName;
}

void CustomLevelMgr::RemoveWaveEventSandStorm(int i_waveIndex, int i_index)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Zombies[i_index] = "";
}

void CustomLevelMgr::UpdateConveyorSeedBankPlant(int i_weight, int i_level, int i_index)
{
	CustomConveyorData& data = m_currentLevelData.LevelParams.SeedBankData.ConveyorList[i_index];
	data.Weight = i_weight;
	data.Level = i_level;
}

void CustomLevelMgr::AddPresetSeedBankPlant(const std::string& i_typeName, int i_index)
{
	m_currentLevelData.LevelParams.SeedBankData.PresetList[i_index] = i_typeName;
}

void CustomLevelMgr::RemovePresetSeedBankPlant(int i_index)
{
	m_currentLevelData.LevelParams.SeedBankData.PresetList[i_index] = "";
}

void CustomLevelMgr::AddTowerDefendPresetSeedBankPlant(const std::string& i_typeName, int i_index)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.PresetPlantList[i_index] = i_typeName;
}

void CustomLevelMgr::AddEvilDaveZombie(int i_index, const std::string& i_typeName)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.ZombieInfos[i_index] = i_typeName;
}

void CustomLevelMgr::RemoveEvilDaveZombie(int i_index)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.ZombieInfos[i_index] = "";
}

void CustomLevelMgr::TryResetTutorialSkipTimer()
{
	if (CheckInTutorial())
		m_skipTutorialTimer = 5;
}

void CustomLevelMgr::UpdatePlantGrid(const std::string& i_typeName, int i_x, int i_y, int i_level, bool i_add)
{
	if (i_add)
		UpdateGridInfo(m_currentLevelData.LevelParams.Elements.PlantInfos, i_typeName, i_x, i_y, i_level);
	else
		RemoveGridInfo(m_currentLevelData.LevelParams.Elements.PlantInfos, i_x, i_y);
}

void CustomLevelMgr::UpdateGridItemGrid(const std::string& i_typeName, int i_x, int i_y, int i_level, bool i_add)
{
	if (i_add)
		UpdateGridInfo(m_currentLevelData.LevelParams.Elements.GridItemInfos, i_typeName, i_x, i_y, i_level);
	else
		RemoveGridInfo(m_currentLevelData.LevelParams.Elements.GridItemInfos, i_x, i_y);
}

std::string CustomLevelMgr::GetStageByCurrentWorldType()
{
	return GetStageByWorldType(GetWorldType());
}

const std::vector<std::string>& CustomLevelMgr::GetDefaultZombieListByCurrentWorld()
{
	return getConfig()->GetDefaultModuleConfigByWorld(m_currentLevelData.World)->DefaultZombieList;
}

const CustomNetworkUploadData& CustomLevelMgr::LoadLevelData(int i_index)
{
	m_currentLevelData = m_dataCreator.GetLevelData(i_index);
	SyncLocalLevelDataToLocalLevelDetails();
	return m_currentLevelDetails;
}

void CustomLevelMgr::UpdateMyFavourite(int levelID, bool favourite)
{
	if (favourite)
		m_favouriteLevelList[levelID] = 1;
	else
		m_favouriteLevelList.erase(levelID);
}

void CustomLevelMgr::AddConveyorSeedBankPlant(const std::string& i_typeName, int i_weight, int i_level, int i_index)
{
	m_currentLevelData.LevelParams.SeedBankData.ConveyorList[i_index] = CustomConveyorData(i_typeName, i_weight, i_level);
}

bool CustomLevelMgr::IsMyFavourite(int levelID)
{
	return m_favouriteLevelList.find(levelID) != m_favouriteLevelList.end();
}

void CustomLevelMgr::SetWorld(CustomLevelNetworkWorldType i_type)
{
	m_currentLevelData.NetworkWorldType = i_type;
	m_currentLevelData.World = GetWorldByWorldType(i_type);
}

void CustomLevelMgr::SaveCurrentLevel()
{
	m_dataCreator.Save(m_currentLevelData);
}

void CustomLevelMgr::TestSaveLevelData()
{
	CustomLevelWorldParams data = TestConstructLevelData();
	m_dataCreator.Save(data);
}

void CustomLevelMgr::AddWaveEventFrostWind(int i_waveIndex, int i_row)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.FrostWind.Winds.push_back(CustomWaveWind(i_row));
}

float CustomLevelMgr::GetGroupValue(const std::string& i_key)
{
	CustomLevelShopData data = CustomLevelShopMgr::GetInstancePtr()->getShopData();
	return data.GetConstraintValue(i_key, 0);
}

bool CustomLevelMgr::IsReported()
{
	return m_currentLevelDetails.Reported == 1;
}

bool CustomLevelMgr::IsPlayCoinObtained()
{
	return m_currentLevelDetails.PlayCoinState == 1;
}

bool CustomLevelMgr::IsSupported()
{
	return m_currentLevelDetails.RateResult == 1;
}

bool CustomLevelMgr::IsNotSupported()
{
	return m_currentLevelDetails.RateResult == 2;
}

bool CustomLevelMgr::IsNoAppraise()
{
	return m_currentLevelDetails.RateResult == 0;
}

bool CustomLevelMgr::IsConveyorValid()
{
	return m_currentLevelData.LevelParams.SeedBankData.Type == CustomSeedBank_Conveyor;
}

bool CustomLevelMgr::IsCurrentNetworkLevelDownloaded()
{
	return m_dataCreator.IsLevelDownload(m_currentLevelDetails.LocalLevelID);
}

bool CustomLevelMgr::GetRailGrid(int i_x, int i_y)
{
	std::vector<RailInfo>& infos = m_currentLevelData.LevelParams.Elements.RailInfo.RailInfos;
	for (size_t i = 0; i != infos.size(); i++)
	{
		if (infos[i].Column == i_x && infos[i].RowStart == i_y)
			return true;
	}
	return false;
}

void CustomLevelMgr::UpdateWaveEventFrostWind(int i_waveIndex, int i_index, int i_row)
{
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.FrostWind.Winds[i_index].Row = i_row;
}

void CustomLevelMgr::RemoveWaveEventFrostWind(int i_waveIndex, int i_index)
{
	std::vector<CustomWaveWind>& winds = m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.FrostWind.Winds;
	winds.erase(winds.begin() + i_index);
}

void CustomLevelMgr::RemoveSet(int i_index)
{
	std::vector<StatueMazeSet>& sets = m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos;
	sets.erase(sets.begin() + i_index);
}

void CustomLevelMgr::RemoveSetMatrix(int i_setIndex, int i_matrixIndex)
{
	std::vector<StatueMazeMatrix>& matrices = m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos[i_setIndex].MatrixInfos;
	matrices.erase(matrices.begin() + i_matrixIndex);
}

void CustomLevelMgr::AddSet(int i_matrixSize, int i_targetNum, float i_displayTime, float i_bonusLife)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos.push_back(StatueMazeSet(i_matrixSize, i_targetNum, i_displayTime, i_bonusLife));
}

void CustomLevelMgr::GetUpgradePlant(int i_index, std::string& i_upgradeTypeName, int& i_killNum)
{
	std::vector<SingleHandedPlantInfo>& infos = m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.PlantInfos;
	if (i_index < infos.size())
	{
		i_upgradeTypeName = infos[i_index].PlantType;
		i_killNum = infos[i_index].KillNum;
	}
}

int CustomLevelMgr::GetSetMatrixSize(int i_setIndex)
{
	std::vector<StatueMazeSet>& sets = m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos;
	if (i_setIndex < (int)sets.size())
		return sets[i_setIndex].MatrixInfos.size();
	return 0;
}

void CustomLevelMgr::UpdateSet(int i_index, int i_matrixSize, int i_targetNum, float i_displayTime, float i_bonusLife)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos[i_index] = StatueMazeSet(i_matrixSize, i_targetNum, i_displayTime, i_bonusLife);
}

void CustomLevelMgr::AddSetMatrix(int i_setIndex, bool i_clockWise)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos[i_setIndex].MatrixInfos.push_back(StatueMazeMatrix(i_clockWise, 0, 0));
}

void CustomLevelMgr::UpdateSetMatrix(int i_setIndex, int i_matrixIndex, bool i_clockWise)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos[i_setIndex].MatrixInfos[i_matrixIndex].ClockWise = i_clockWise;
}

void CustomLevelMgr::AddEvilDavePlant(int i_x, int i_y, const std::string& i_typeName)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries.push_back(EvilDavePlantEntry(i_x, i_y, i_typeName));
}

void CustomLevelMgr::AddTowerDefendRoad(int i_x, int i_y, const std::string& i_imgName)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.Roads.push_back(TowerDefendRoadInfo(i_x, i_y, i_imgName));
}

void CustomLevelMgr::FilterLevelName(std::string& i_levelName)
{
	if (utf8_str_len(i_levelName) > 7)
	{
		i_levelName = utf8_substr(i_levelName, 0, 7);
		i_levelName += "...";
	}
}

void CustomLevelMgr::AddRandomZombies()
{
	const ModuleConfig* config = getConfig()->GetDefaultModuleConfigByWorld(m_currentLevelData.World);
	if (config)
	{
		for (int i = 0; i < config->DefaultWaveList.size(); i++)
			ProcessDefaultWave(config->DefaultWaveList[i], i);
	}
}

LevelDefinitionPtr CustomLevelMgr::TryLoadLevelDef(const std::string& i_levelName)
{
	if (IsCustomLevel(i_levelName))
		return m_creator.LoadLevelDef(i_levelName);
	return nullptr;
}

void CustomLevelMgr::SetVaseBreakerContent(int i_index, VaseType i_type, const std::string& i_typeName, int i_count)
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].Type = i_type;
	m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].TypeName = i_typeName;
	m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].Count = i_count;
}

void CustomLevelMgr::RemoveStartingPlant()
{
	m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.StartingPlantType = "";
}

void CustomLevelMgr::UpdateRailInfo(std::vector<RailInfo>& i_infos, int i_x, int i_y)
{
	i_infos.push_back(RailInfo(i_x, i_y, i_y));
}

void CustomLevelMgr::SyncUploadedDataToLocal()
{
	m_currentLevelData.NetworkLevelID = m_currentUploadedData.LevelID;
	m_currentLevelData.NetworkAuthorHeadshotID = m_currentUploadedData.AuthorHeadshotID;
	m_currentLevelData.NetworkAuthorName = m_currentUploadedData.AuthorName;
	m_currentLevelData.NetworkUpdatedTime = m_currentUploadedData.UpdatedTime;
	m_currentLevelData.NetworkUploadedTime = m_currentUploadedData.UploadedTime;
	m_currentLevelData.HasUploaded = true;
	SaveCurrentLevel();
}

void CustomLevelMgr::UpdateGridInfo(std::vector<PlacementInfo>& i_infos, const std::string& i_typeName, int i_x, int i_y, int i_level)
{
	for (PlacementInfo& info : i_infos)
	{
		if (info.GridX == i_x && info.GridY == i_y)
		{
			info.TypeName = i_typeName;
			return;
		}
	}
	i_infos.push_back(PlacementInfo(i_x, i_y, i_level, i_typeName));
}

void CustomLevelMgr::RemoveGridInfo(std::vector<PlacementInfo>& i_infos, int i_x, int i_y)
{
	std::vector<PlacementInfo>::iterator it = std::remove_if(i_infos.begin(), i_infos.end(), [=](const PlacementInfo& i_info) { return i_info.GridX == i_x && i_info.GridY == i_y; });
	if (it != i_infos.end())
		i_infos.erase(it, i_infos.end());
}

void CustomLevelMgr::RemoveRailInfo(std::vector<RailInfo>& i_infos, int i_x, int i_y)
{
	std::vector<RailInfo>::iterator it = std::remove_if(i_infos.begin(), i_infos.end(), [=](const RailInfo& i_info) { return i_info.Column == i_x && i_info.RowEnd == i_y; });
	if (it != i_infos.end())
		i_infos.erase(it, i_infos.end());
}

bool CustomLevelMgr::GetPowerTile(int i_x, int i_y, PowerTileClass& i_type)
{
	std::vector<CustomPowerTileInfo>& infos = m_currentLevelData.LevelParams.Elements.PowerTileInfos;
	for (size_t i = 0; i < infos.size(); ++i)
	{
		if (infos[i].GridX == i_x && infos[i].GridY == i_y)
		{
			i_type = infos[i].Type;
			return true;
		}
	}
	return false;
}

void CustomLevelMgr::RemovePowerTile(int i_x, int i_y)
{
	std::vector<CustomPowerTileInfo>& infos = m_currentLevelData.LevelParams.Elements.PowerTileInfos;
	std::vector<CustomPowerTileInfo>::iterator it = std::remove_if(infos.begin(), infos.end(), [=](const CustomPowerTileInfo& i_info) { return i_info.GridX == i_x && i_info.GridY == i_y; });
	if (it != infos.end())
		infos.erase(it, infos.end());
}

void CustomLevelMgr::UpdatePowerTile(PowerTileClass i_type, int i_x, int i_y)
{
	std::vector<CustomPowerTileInfo>& infos = m_currentLevelData.LevelParams.Elements.PowerTileInfos;
	for (CustomPowerTileInfo& info : infos)
	{
		if (info.GridX == i_x && info.GridY == i_y)
		{
			info.Type = i_type;
			return;
		}
	}
	infos.push_back(CustomPowerTileInfo(i_type, i_x, i_y));
}

void CustomLevelMgr::RemoveEvilDavePlant(int i_x, int i_y)
{
	std::vector<EvilDavePlantEntry>& infos = m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries;
	std::vector<EvilDavePlantEntry>::iterator it = std::remove_if(infos.begin(), infos.end(), [=](const EvilDavePlantEntry& i_info) { return i_info.GridX == i_x && i_info.GridY == i_y; });
	if (it != infos.end())
		infos.erase(it, infos.end());
}

void CustomLevelMgr::RemoveTowerDefendRoad(int i_x, int i_y)
{
	std::vector<TowerDefendRoadInfo>& infos = m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.Roads;
	std::vector<TowerDefendRoadInfo>::iterator it = std::remove_if(infos.begin(), infos.end(), [=](const TowerDefendRoadInfo& i_info) { return i_info.GridX == i_x && i_info.GridY == i_y; });
	if (it != infos.end())
		infos.erase(it, infos.end());
}

bool CustomLevelMgr::GetPlantGrid(int i_x, int i_y, std::string& i_typeName, int& i_level)
{
	for (size_t i = 0; i < m_currentLevelData.LevelParams.Elements.PlantInfos.size(); ++i)
	{
		if (m_currentLevelData.LevelParams.Elements.PlantInfos[i].GridX == i_x && m_currentLevelData.LevelParams.Elements.PlantInfos[i].GridY == i_y)
		{
			i_typeName = m_currentLevelData.LevelParams.Elements.PlantInfos[i].TypeName;
			i_level = m_currentLevelData.LevelParams.Elements.PlantInfos[i].Level;
			return true;
		}
	}
	return false;
}

bool CustomLevelMgr::GetEvilDavePlantGrid(int i_x, int i_y, std::string& i_typeName)
{
	for (size_t i = 0; i < m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries.size(); ++i)
	{
		if (m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries[i].GridX == i_x && m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries[i].GridY == i_y)
		{
			i_typeName = m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.PlantEntries[i].TypeName;
			return true;
		}
	}
	return false;
}

bool CustomLevelMgr::GetTowerDefendRoad(int i_x, int i_y, std::string& i_typeName)
{
	std::vector<TowerDefendRoadInfo>& roads = m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.Roads;
	std::vector<TowerDefendRoadInfo>::iterator it = std::find_if(roads.begin(), roads.end(), [=](const TowerDefendRoadInfo& i_info) { return i_info.GridX == i_x && i_info.GridY == i_y; });
	bool found = it != roads.end();
	if (found)
		i_typeName = (*it).Img;
	return found;
}

bool CustomLevelMgr::GetGridItemGrid(int i_x, int i_y, std::string& i_typeName)
{
	for (size_t i = 0; i < m_currentLevelData.LevelParams.Elements.GridItemInfos.size(); ++i)
	{
		if (m_currentLevelData.LevelParams.Elements.GridItemInfos[i].GridX == i_x && m_currentLevelData.LevelParams.Elements.GridItemInfos[i].GridY == i_y)
		{
			i_typeName = m_currentLevelData.LevelParams.Elements.GridItemInfos[i].TypeName;
			return true;
		}
	}
	return false;
}

void CustomLevelMgr::AddSeedBankPlantBlackList(const std::string& i_typeName)
{
	if (std::find(m_currentLevelData.LevelParams.SeedBankData.BlackList.begin(), m_currentLevelData.LevelParams.SeedBankData.BlackList.end(), i_typeName) == m_currentLevelData.LevelParams.SeedBankData.BlackList.end())
	{
		m_currentLevelData.LevelParams.SeedBankData.BlackList.push_back(i_typeName);
	}
}

void CustomLevelMgr::RemoveSeedBankPlantBlackList(const std::string& i_typeName)
{
	std::vector<std::string>::iterator it = std::remove(m_currentLevelData.LevelParams.SeedBankData.BlackList.begin(), m_currentLevelData.LevelParams.SeedBankData.BlackList.end(), i_typeName);
	if (it != m_currentLevelData.LevelParams.SeedBankData.BlackList.end())
		m_currentLevelData.LevelParams.SeedBankData.BlackList.erase(it, m_currentLevelData.LevelParams.SeedBankData.BlackList.end());
}

void CustomLevelMgr::RemoveUpgradePlant(int i_index)
{
	std::vector<SingleHandedPlantInfo>& infos = m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.PlantInfos;
	if (i_index < infos.size())
		infos.erase(infos.begin() + i_index);
}

void CustomLevelMgr::RemoveAllZombies()
{
	std::vector<CustomWave>& waves = m_currentLevelData.LevelParams.WaveData.Waves;
	for (size_t i = 0; i < waves.size(); ++i)
	{
		for (size_t j = 0; j < waves[i].Zombies.size(); ++j)
			waves[i].Zombies[j] = CustomWaveZombie();
	}
}

void CustomLevelMgr::RemoveConveyorSeedBankPlant(int i_index)
{
	m_currentLevelData.LevelParams.SeedBankData.ConveyorList[i_index] = CustomConveyorData("", 0, -1);
}

bool CustomLevelMgr::RemoveSingleHandedWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	std::vector<SingleHandedWaveZombie>& zombies = m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].Zombies;
	for (int i = 0; i < zombies.size(); ++i)
	{
		if (zombies[i].ZombiePlaceRow == i_row && i % 3 == i_col)
		{
			zombies[i].ZombieType = "";
			m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].Zombies[i].ZombiePlaceRow = -1;
			return true;
		}
	}
	return false;
}

bool CustomLevelMgr::RemoveTowerDefendWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	std::vector<TowerDefendWaveZombie>& zombies = m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.WaveData.Waves[i_waveIndex].Zombies;
	int count = 0;
	for (size_t i = 0; i < zombies.size(); ++i)
	{
		if (zombies[i].ZombiePlaceRow == i_row)
		{
			if (count == i_col)
			{
				zombies[i].ZombieType = "";
				m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.WaveData.Waves[i_waveIndex].Zombies[i].ZombiePlaceRow = -1;
				return true;
			}
			++count;
		}
	}
	return false;
}

void CustomLevelMgr::GetWaveRowZombies(int i_waveIndex, int i_row, std::vector<std::string>& i_zombieList)
{
	i_zombieList.clear();
	std::vector<CustomWaveZombie>& zombies = m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Zombies;
	for (size_t i = 0; i < zombies.size(); ++i)
	{
		if (zombies[i].ZombiePlaceRow == i_row)
			i_zombieList.push_back(zombies[i].ZombieType);
	}
}

void CustomLevelMgr::AddWaveZombie(int i_waveIndex, const std::string& i_typeName, int i_row, int i_col, int i_level)
{
	int index = i_row * 3 + i_col;
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Zombies[index] = CustomWaveZombie(i_typeName, i_row, i_level);
}

bool CustomLevelMgr::RemoveWaveZombie(int i_waveIndex, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Zombies[index] = CustomWaveZombie();
	return true;
}

void CustomLevelMgr::AddSingleHandedWaveZombie(int i_waveIndex, const std::string& i_typeName, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].Zombies[index] = SingleHandedWaveZombie(i_typeName, i_row);
}

void CustomLevelMgr::GetSingleHandedWaveRowZombies(int i_waveIndex, int i_row, std::vector<std::string>& i_zombieList)
{
	i_zombieList.clear();
	std::vector<SingleHandedWaveZombie>& zombies = m_currentLevelData.LevelParams.Challenge.ChallengeData.SingleHanded.WaveData.Waves[i_waveIndex].Zombies;
	for (size_t i = 0; i < zombies.size(); ++i)
	{
		if (zombies[i].ZombiePlaceRow == i_row)
			i_zombieList.push_back(zombies[i].ZombieType);
	}
}

void CustomLevelMgr::AddTowerDefendWaveZombie(int i_waveIndex, const std::string& i_typeName, int i_row, int i_col)
{
	int index = i_row * 3 + i_col;
	m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.WaveData.Waves[i_waveIndex].Zombies[index] = TowerDefendWaveZombie(i_typeName, i_row);
}

void CustomLevelMgr::GetTowerDefendWaveRowZombies(int i_waveIndex, int i_row, std::vector<std::string>& i_zombieList)
{
	i_zombieList.clear();
	std::vector<TowerDefendWaveZombie>& zombies = m_currentLevelData.LevelParams.Challenge.ChallengeData.TowerDefend.WaveData.Waves[i_waveIndex].Zombies;
	for (size_t i = 0; i < zombies.size(); ++i)
	{
		if (zombies[i].ZombiePlaceRow == i_row)
			i_zombieList.push_back(zombies[i].ZombieType);
	}
}

void CustomLevelMgr::SetMode(CustomLevelNetworkLevelMode i_mode)
{
	m_currentLevelData.NetworkLevelMode = i_mode;
	switch (i_mode)
	{
	case LevelMode_Conveyor:
		SetSeedBankType(CustomSeedBank_Conveyor);
		break;
	case LevelMode_LastStand:
		SetLastStandStartingSun(500);
		SetLastStandPlantfood(3);
		break;
	case LevelMode_StatueMaze:
		SetWorld(WorldType_Statue);
		break;
	case LevelMode_CrazyBoss:
		SetWorld(WorldType_EvilDave);
		break;
	case LevelMode_TowerDefence:
		SetWorld(WorldType_TowerDefend);
		break;
	case LevelMode_SingleHanded:
		SetWorld(WorldType_SingleHanded);
		break;
	case LevelMode_VaseBreaker:
		SetWorld(WorldType_VaseBreaker);
		break;
	}
}

void CustomLevelMgr::SetAllZombiesLevel(int i_level)
{
	for (size_t i = 0; i < m_currentLevelData.LevelParams.WaveData.Waves.size(); ++i)
	{
		for (size_t j = 0; j < m_currentLevelData.LevelParams.WaveData.Waves[i].Zombies.size(); ++j)
		{
			if (m_currentLevelData.LevelParams.WaveData.Waves[i].Zombies[j].ZombieType != "")
				m_currentLevelData.LevelParams.WaveData.Waves[i].Zombies[j].Level = i_level;
		}
	}
}

std::string CustomLevelMgr::GetWorldByWorldType(CustomLevelNetworkWorldType i_type)
{
	return GetValueByWorldType(i_type, true);
}

std::string CustomLevelMgr::GetStageByWorldType(CustomLevelNetworkWorldType i_type)
{
	return GetValueByWorldType(i_type, false);
}

CustomLevelNetworkWorldType CustomLevelMgr::GetWorldTypeByWorld(const std::string& i_world)
{
	for (std::map<int, CustomLevelWorldInfo>::iterator it = g_worldTypeMaps.begin(); it != g_worldTypeMaps.end(); ++it)
	{
		if (it->second.World == i_world)
			return (CustomLevelNetworkWorldType)it->first;
	}
	return WorldType_Egypt;
}

std::string CustomLevelMgr::GetValueByWorldType(CustomLevelNetworkWorldType i_type, bool i_world)
{
	std::map<int, CustomLevelWorldInfo>::iterator it = g_worldTypeMaps.find(i_type);
	if (it != g_worldTypeMaps.end())
	{
		return i_world ? it->second.World : it->second.Stage;
	}
	return "";
}

CustomLevelWorldInfo CustomLevelMgr::GetWorldInfoByWorldType(CustomLevelNetworkWorldType i_type)
{
	std::map<int, CustomLevelWorldInfo>::iterator it = g_worldTypeMaps.find(i_type);
	if (it != g_worldTypeMaps.end())
		return it->second;
	return CustomLevelWorldInfo("egypt", "egypt");
}

std::string CustomLevelMgr::GetAppraiseTagInfo(int i_id)
{
	for (size_t i = 0; i < m_activityExtraData.AppraiseTagList.size(); ++i)
	{
		if (m_activityExtraData.AppraiseTagList[i].ID == i_id)
			return m_activityExtraData.AppraiseTagList[i].MSG;
	}
	return "";
}

bool CustomLevelMgr::IsWaveEventSandStormVaild(int i_waveIndex)
{
	for (size_t i = 0; i < m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Zombies.size();)
	{
		const std::string& zombie = m_currentLevelData.LevelParams.WaveData.Waves[i_waveIndex].Event.SandStorm.Zombies[i];
		++i;
		if (zombie != "")
			return true;
	}
	return false;
}

bool CustomLevelMgr::IsEvilDaveValid()
{
	if (!m_currentLevelData.LevelParams.Challenge.HasEvilDave())
		return false;
	std::vector<std::string>& infos = m_currentLevelData.LevelParams.Challenge.ChallengeData.EvilDave.ZombieInfos;
	return !(std::find_if(infos.begin(), infos.end(), [](const std::string& i_name) { return i_name != ""; }) == infos.end());
}

void CustomLevelMgr::GetVaseBreakerContent(int i_index, VaseType& i_type, std::string& i_typeName, int& i_count)
{
	i_type = m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].Type;
	i_typeName = m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].TypeName;
	i_count = m_currentLevelData.LevelParams.Challenge.ChallengeData.VaseBreaker.VaseInfos[i_index].Count;
}

void CustomLevelMgr::TestDeleteLevelData()
{
	m_dataCreator.Load();
	CustomLevelWorldParams params(m_dataCreator.GetLevelData(0));
	m_dataCreator.DeleteLevelData(params);
}

void CustomLevelMgr::TestLevelTemplate()
{
	LoadLevelDatas();
	LoadLevelData(0);
	TestCreateUIData();
	SaveCurrentLevel();
	LoadLevelDatas();
	LoadLevelData(0);
	StartLoadedLevel();
}

void CustomLevelMgr::OnDownloadedFinish(bool i_save, bool i_success)
{
	if (i_success)
	{
		if (!i_save)
		{
			GenerateTemplateAndStart(m_tempDownloadedData, LEVELSOURCE_CustomLevelDownload);
			return;
		}
		LoadLevelDatas();
		gMessageRouter->Broadcast(Message::CustomLevelNetworkResponseReceived, 13, 2);
	}
	else
		gMessageRouter->Broadcast(Message::CustomLevelNetworkResponseReceived, 13, 3);
}

void CustomLevelMgr::SetSetRotateAndWaitTime(int i_setIndex, float i_rotateTime, float i_waitTime)
{
	for (StatueMazeMatrix& matrix : m_currentLevelData.LevelParams.Challenge.ChallengeData.StatueMaze.SetInfos[i_setIndex].MatrixInfos)
	{
		matrix.WaitTime = i_waitTime;
		matrix.RotateTime = i_rotateTime;
	}
}

bool CustomLevelMgr::IsValueValid(const std::string& i_key, const std::string& i_value)
{
	CustomLevelShopData shopData(CustomLevelShopMgr::GetInstancePtr()->getShopData());
	std::vector<std::string> values = shopData.GetConstraintValue(i_key);
	return std::find(values.begin(), values.end(), i_value) != values.end();
}

bool CustomLevelMgr::IsValueValid(const std::string& i_key, float i_value, bool i_greater)
{
	CustomLevelShopData shopData(CustomLevelShopMgr::GetInstancePtr()->getShopData());
	float limit = shopData.GetConstraintValue(i_key, 0);
	return i_greater ? i_value >= limit : i_value <= limit;
}

void CustomLevelMgr::FillFavouriteLevelMap(std::vector<CustomNetworkPreviewData> list)
{
	m_favouriteLevelList.clear();
	for (const CustomNetworkPreviewData& data : list)
		m_favouriteLevelList[data.LevelID] = 1;
}

void CustomLevelMgr::TestLoadLevelData()
{
	m_dataCreator.Load();
	for (const CustomLevelWorldParams& data : m_dataCreator.GetLevelDatas())
		CustomLevelWorldParams params(data);
}

const std::vector<CustomPreviewData> CustomLevelMgr::LoadLevelDatas()
{
	m_dataCreator.Load();
	std::vector<CustomPreviewData> previews;
	std::vector<CustomLevelWorldParams> datas = m_dataCreator.GetLevelDatas();
	for (CustomLevelWorldParams& data : datas)
	{
		CustomPreviewData preview;
		preview.World = data.World;
		preview.LevelName = data.NetworkLevelName;
		preview.LevelMode = data.NetworkLevelMode;
		preview.HasUploaded = data.HasUploaded;
		preview.LevelID = data.NetworkLevelID;
		previews.push_back(preview);
	}
	return previews;
}

std::string CustomLevelMgr::ConstructNetworkLevelData(const CustomLevelWorldParams& i_params)
{
	std::string json = "";
	NetworkCustomLevelData data;
	data.m_params = i_params;
	json = data.SerializeObj();
	return json;
}

bool CustomLevelMgr::SaveNetworkLevelData(const std::string& i_json, bool i_save, bool i_self)
{
	if (i_json.empty())
		return false;
	NetworkCustomLevelData data;
	if (!data.SerializeJson(i_json))
		return false;
	CustomLevelWorldParams params(data.m_params);
	if (i_save)
	{
		if (i_self)
		{
			params.NetworkLevelName = m_currentSelfDownloadData.LevelName;
			params.NetworkLevelID = m_currentSelfDownloadData.LevelID;
			params.NetworkAuthorHeadshotID = m_currentSelfDownloadData.AuthorHeadshotID;
			params.NetworkAuthorName = m_currentSelfDownloadData.AuthorName;
			params.HasUploaded = true;
		}
		else
		{
			params.NetworkLevelID = 0;
			params.NetworkUploadedTime = "";
			params.NetworkUpdatedTime = "";
			params.NetworkAuthorName = "";
			params.NetworkAuthorHeadshotID = 0;
			params.NetworkLevelName = m_currentLevelDetails.LevelName;
		}
		m_dataCreator.Save(params);
	}
	else
		m_tempDownloadedData = params;
	return true;
}

std::string CustomLevelMgr::GenerateTemplate(const CustomLevelWorldParams& i_params)
{
	Reset();
	InitModules(i_params);
	m_creator.CreateLevel(i_params.LevelParams);
	const CustomLevelConfig* config = getConfig();
	if (!config)
		return "";
	for (CustomLevelTemplate* module : m_modules)
	{
		if (!module->GenerateTemplate(m_creator, i_params, config))
			return "";
	}
	return m_creator.SaveLevelDef(i_params);
}

void CustomLevelMgr::initializeDefaultModules()
{
	m_modules.push_back(new CustomLevelBasicTemplate(this));
	m_modules.push_back(new CustomLevelWaveTemplate(this));
	m_modules.push_back(new CustomLevelSeedBankTemplate(this));
	m_modules.push_back(new CustomLevelElementsTemplate(this));
}

void CustomLevelMgr::initOtherModules(const CustomLevelWorldParams& i_params)
{
	const CustomChallenge& challenge = i_params.LevelParams.Challenge;
	if (!challenge.HasAnyChallenge())
		return;
	m_modules.push_back(new CustomLevelChallengeTemplate(this));
	if (challenge.HasLastStand())
		m_modules.push_back(new CustomLevelChallengeLastStandTemplate(this));
	if (challenge.HasMolds())
		m_modules.push_back(new CustomLevelChallengeMoldsTemplate(this));
	if (challenge.HasStatueMaze())
		m_modules.push_back(new CustomLevelChallengeStatueMazeTemplate(this));
	if (challenge.HasEvilDave())
		m_modules.push_back(new CustomLevelChallengeEvilDaveTemplate(this));
	if (challenge.HasTowerDefend())
		m_modules.push_back(new CustomLevelChallengeTowerDefendTemplate(this));
	if (challenge.HasSingleHanded())
		m_modules.push_back(new CustomLevelChallengeSingleHandedTemplate(this));
	if (challenge.HasVaseBreaker())
		m_modules.push_back(new CustomLevelChallengeVaseBreakerTemplate(this));
}

void CustomLevelMgr::FilterGroup(const std::string& i_key, std::vector<std::string>& i_outerGroup)
{
	CustomLevelShopData shopData(CustomLevelShopMgr::GetInstancePtr()->getShopData());
	std::vector<std::string> values = shopData.GetConstraintValue(i_key);
	for (int i = (int)i_outerGroup.size() - 1; i >= 0; --i)
	{
		std::string name = i_outerGroup[i];
		std::vector<std::string>::iterator it = std::find(values.begin(), values.end(), name);
		if (it == values.end())
			i_outerGroup.erase(i_outerGroup.begin() + i);
	}
}
