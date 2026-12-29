//
//  LMMessageRouter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "LuaEngine/LMMessageRouter.h"
#include "LuaEngine/CLuaEngine.h"
#include "LuaEngine/tolua++.h"
#include "PvZ/GameEventMgr.h"
#include "PvZ/ConveyorSeedBank.h"
#include "PvZ/DamageInfo.h"
#include "PvZ/DangerRoomInfo.h"
#include "PvZ/MetricsCollector.h"
#include "PvZ/TreasureConfig.h"
#include "SexyAppFramework/SexyVector.h"

using namespace Lua;

LMMessageRouter* gLuaMessageRouter;

/////////////// Lua stack helpers ///////////////

static void PushBool(long i_value)
{
	tolua_pushboolean(gLuaEngine->m_luaState, i_value);
}

static void PushInt(double i_value)
{
	tolua_pushvalue(gLuaEngine->m_luaState, i_value);
}

static void PushNumber(double i_value)
{
	tolua_pushnumber(gLuaEngine->m_luaState, i_value);
}

static void PushString(const std::string& i_value)
{
	tolua_pushstring(gLuaEngine->m_luaState, i_value.c_str());
}

static void PushUserType(const void* i_value, const char* i_type)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)i_value, i_type);
}

static void PushUserType(const Sexy::Point& i_value, const char* i_type)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, i_type);
}

static void PushUserType(DamageInfo& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "DamageInfo");
}

static void PushUserType(const WaveType::WaveType& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "WaveType::WaveType");
}

static void PushUserType(const Sexy::RtWeakPtr<PlayerInfo>& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "PlayerInfoPtr");
}

static void PushUserType(const DamageInfo& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "DamageInfo");
}

static void PushUserType(const Sexy::SexyVector3& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "Sexy::SexyVector3");
}

static void PushUserType(std::vector<LogCacheInfo>& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "std::vector<LogCacheInfo>");
}

static void PushUserType(std::vector<const TreasureReward*>& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "std::vector<const TreasureReward*>");
}

static void PushUserType(std::vector<PlantInfo>& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "std::vector<PlantInfo>");
}

static void PushUserType(const DangerRoomInfo& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "DangerRoomInfo");
}

static void PushUserType(const ConveyorRemoveSeedInstruction& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "ConveyorRemoveSeedInstruction");
}

static void PushUserType(const ConveyorAddSeedInstruction& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "ConveyorAddSeedInstruction");
}

static void PushUserType(const Sexy::RtWeakPtr<MagentoProductProps>& i_value)
{
	tolua_pushusertype(gLuaEngine->m_luaState, (void*)&i_value, "MagentoProductPropsPtr");
}

/////////////// Lifecycle ///////////////

StackClean::StackClean(lua_State* i_state, int i_top)
	: m_state(i_state)
	, m_top(i_top)
{
}

StackClean::~StackClean()
{
	lua_settop(m_state, m_top);
}

LMMessageRouter::LMMessageRouter()
{
	gLuaMessageRouter = this;
}

LMMessageRouter::~LMMessageRouter()
{
}

/////////////// Subscriptions ///////////////

void LMMessageRouter::Init()
{
	gMessageRouter->Subscribe(&Message::LuaNotifyGeneral, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLuaNotifyGeneral));
	gMessageRouter->Subscribe(&Message::BattleStatementUIMouseDown, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBattleStatementUIMouseDown));
	gMessageRouter->Subscribe(&Message::GameWon, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameWon));
	gMessageRouter->Subscribe(&Message::GameLost, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameLost));
	gMessageRouter->Subscribe(&Message::LevelLoadComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLevelLoadComplete));
	gMessageRouter->Subscribe(&Message::LevelStarting, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLevelStarting));
	gMessageRouter->Subscribe(&Message::ReadyForLawnItems, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReadyForLawnItems));
	gMessageRouter->Subscribe(&Message::MissionFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissionFinish));
	gMessageRouter->Subscribe(&Message::GameplayEnded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameplayEnded));
	gMessageRouter->Subscribe(&Message::LevelEnded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLevelEnded));
	gMessageRouter->Subscribe(&Message::GamePaused, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGamePaused));
	gMessageRouter->Subscribe(&Message::GameUnpaused, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameUnpaused));
	gMessageRouter->Subscribe(&Message::PlantGrowthAndDecayPaused, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantGrowthAndDecayPaused));
	gMessageRouter->Subscribe(&Message::PlantGrowthAndDecayResumed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantGrowthAndDecayResumed));
	gMessageRouter->Subscribe(&Message::SunIsInsufficient, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunIsInsufficient));
	gMessageRouter->Subscribe(&Message::ReadyForFlameExtinguished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReadyForFlameExtinguished));
	gMessageRouter->Subscribe(&Message::ReadyForFuseLitEnd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReadyForFuseLitEnd));
	gMessageRouter->Subscribe(&Message::ClearBoard, Sexy::MakeDelegate(*this, &LMMessageRouter::OnClearBoard));
	gMessageRouter->Subscribe(&Message::PlantBloverBlowAwayJetpackZombie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantBloverBlowAwayJetpackZombie));
	gMessageRouter->Subscribe(&Message::FireSingleHandedRockets, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFireSingleHandedRockets));
	gMessageRouter->Subscribe(&Message::TakeImmediatePlantFood, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTakeImmediatePlantFood));
	gMessageRouter->Subscribe(&Message::EnableGridItems, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEnableGridItems));
	gMessageRouter->Subscribe(&Message::ContentDownloaderFinished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnContentDownloaderFinished));
	gMessageRouter->Subscribe(&Message::ConveyorPickingSeed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnConveyorPickingSeed));
	gMessageRouter->Subscribe(&Message::NPCSpawnFakeCoins, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNPCSpawnFakeCoins));
	gMessageRouter->Subscribe(&Message::DangerRoomReady, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomReady));
	gMessageRouter->Subscribe(&Message::EliminateOnce, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEliminateOnce));
	gMessageRouter->Subscribe(&Message::takeFreezingWind, Sexy::MakeDelegate(*this, &LMMessageRouter::OntakeFreezingWind));
	gMessageRouter->Subscribe(&Message::takeSpawnShield, Sexy::MakeDelegate(*this, &LMMessageRouter::OntakeSpawnShield));
	gMessageRouter->Subscribe(&Message::RefreshCurrentPlantList, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshCurrentPlantList));
	gMessageRouter->Subscribe(&Message::GachaTutorialFinished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGachaTutorialFinished));
	gMessageRouter->Subscribe(&Message::ForceReloadData, Sexy::MakeDelegate(*this, &LMMessageRouter::OnForceReloadData));
	gMessageRouter->Subscribe(&Message::AccountIdChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAccountIdChanged));
	gMessageRouter->Subscribe(&Message::StartPersistorLoad, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStartPersistorLoad));
	gMessageRouter->Subscribe(&Message::AppEnteredBackground, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAppEnteredBackground));
	gMessageRouter->Subscribe(&Message::AppLostFocus, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAppLostFocus));
	gMessageRouter->Subscribe(&Message::AppResumeFocus, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAppResumeFocus));
	gMessageRouter->Subscribe(&Message::DownloaderCompletedAll, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDownloaderCompletedAll));
	gMessageRouter->Subscribe(&Message::DownloaderError, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDownloaderError));
	gMessageRouter->Subscribe(&Message::StartButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStartButtonPressed));
	gMessageRouter->Subscribe(&Message::MainMenuLoaded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMainMenuLoaded));
	gMessageRouter->Subscribe(&Message::ProfileSelected, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileSelected));
	gMessageRouter->Subscribe(&Message::GameStart, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameStart));
	gMessageRouter->Subscribe(&Message::StartGameOffLine, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStartGameOffLine));
	gMessageRouter->Subscribe(&Message::TmallClick, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTmallClick));
	gMessageRouter->Subscribe(&Message::CheckUpdateClick, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCheckUpdateClick));
	gMessageRouter->Subscribe(&Message::StartNewVersionGame, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStartNewVersionGame));
	gMessageRouter->Subscribe(&Message::GameReady, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameReady));
	gMessageRouter->Subscribe(&Message::DangerRoomAwardGet, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomAwardGet));
	gMessageRouter->Subscribe(&Message::SNSFlow, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSNSFlow));
	gMessageRouter->Subscribe(&Message::PlayerLogout, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlayerLogout));
	gMessageRouter->Subscribe(&Message::GameBegin, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameBegin));
	gMessageRouter->Subscribe(&Message::GameEnd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameEnd));
	gMessageRouter->Subscribe(&Message::GetUpdateReward, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetUpdateReward));
	gMessageRouter->Subscribe(&Message::NextWaveButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNextWaveButtonPressed));
	gMessageRouter->Subscribe(&Message::OakArrowAdd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakArrowAdd));
	gMessageRouter->Subscribe(&Message::OakArrowManualReload, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakArrowManualReload));
	gMessageRouter->Subscribe(&Message::OakArrowAutoReload, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakArrowAutoReload));
	gMessageRouter->Subscribe(&Message::PersistorLoadComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPersistorLoadComplete));
	gMessageRouter->Subscribe(&Message::PauseButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPauseButtonPressed));
	gMessageRouter->Subscribe(&Message::PlantFoodStart, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantFoodStart));
	gMessageRouter->Subscribe(&Message::PlantFire, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantFire));
	gMessageRouter->Subscribe(&Message::BananaSelected, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBananaSelected));
	gMessageRouter->Subscribe(&Message::BananaLaunched, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBananaLaunched));
	gMessageRouter->Subscribe(&Message::BananaTappedOnCooldown, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBananaTappedOnCooldown));
	gMessageRouter->Subscribe(&Message::HolonutWillDie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnHolonutWillDie));
	gMessageRouter->Subscribe(&Message::StreetLampApplyFood, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStreetLampApplyFood));
	gMessageRouter->Subscribe(&Message::StreetLampEndFoodEffect, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStreetLampEndFoodEffect));
	gMessageRouter->Subscribe(&Message::NoticeAccessoryUIClose, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNoticeAccessoryUIClose));
	gMessageRouter->Subscribe(&Message::RefreshAvatarCardData, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshAvatarCardData));
	gMessageRouter->Subscribe(&Message::AccessorySaleComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAccessorySaleComplete));
	gMessageRouter->Subscribe(&Message::ExchangeComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnExchangeComplete));
	gMessageRouter->Subscribe(&Message::ActionComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnActionComplete));
	gMessageRouter->Subscribe(&Message::PlantfoodButtonPrimed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodButtonPrimed));
	gMessageRouter->Subscribe(&Message::RefreshCurrentList, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshCurrentList));
	gMessageRouter->Subscribe(&Message::TutorialFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTutorialFinish));
	gMessageRouter->Subscribe(&Message::LevelUpTutorialFinishFirstStep, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLevelUpTutorialFinishFirstStep));
	gMessageRouter->Subscribe(&Message::RefreshCardData, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshCardData));
	gMessageRouter->Subscribe(&Message::RefreshSkillButtonRender, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshSkillButtonRender));
	gMessageRouter->Subscribe(&Message::KeyCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnKeyCurrencyChanged));
	gMessageRouter->Subscribe(&Message::BombUnlocked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBombUnlocked));
	gMessageRouter->Subscribe(&Message::GetCoinsFromPlantBag, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetCoinsFromPlantBag));
	gMessageRouter->Subscribe(&Message::RechargeCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRechargeCurrencyChanged));
	gMessageRouter->Subscribe(&Message::BuyNewerPresent, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBuyNewerPresent));
	gMessageRouter->Subscribe(&Message::CardPlayBuyFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCardPlayBuyFinish));
	gMessageRouter->Subscribe(&Message::FestivalGameModeCountChange, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFestivalGameModeCountChange));
	gMessageRouter->Subscribe(&Message::ServerTimeReceived, Sexy::MakeDelegate(*this, &LMMessageRouter::OnServerTimeReceived));
	gMessageRouter->Subscribe(&Message::BuyItemPaySuccess, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBuyItemPaySuccess));
	gMessageRouter->Subscribe(&Message::PlantGiftPaymentSuccess, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantGiftPaymentSuccess));
	gMessageRouter->Subscribe(&Message::ProfileListChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileListChanged));
	gMessageRouter->Subscribe(&Message::PurchaseDialogClosed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPurchaseDialogClosed));
	gMessageRouter->Subscribe(&Message::ReflashStoreGiftUI, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReflashStoreGiftUI));
	gMessageRouter->Subscribe(&Message::ChangeStoreDisplayerButton, Sexy::MakeDelegate(*this, &LMMessageRouter::OnChangeStoreDisplayerButton));
	gMessageRouter->Subscribe(&Message::FreeplantingCheatEnabled, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFreeplantingCheatEnabled));
	gMessageRouter->Subscribe(&Message::FreeplantingCheatDisabled, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFreeplantingCheatDisabled));
	gMessageRouter->Subscribe(&Message::RechargeCheckOnServerComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRechargeCheckOnServerComplete));
	gMessageRouter->Subscribe(&Message::FetchVersionComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFetchVersionComplete));
	gMessageRouter->Subscribe(&Message::ReviveSucceed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReviveSucceed));
	gMessageRouter->Subscribe(&Message::ReviveClose, Sexy::MakeDelegate(*this, &LMMessageRouter::OnReviveClose));
	gMessageRouter->Subscribe(&Message::PlayFloatingIceCarryingAnim, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlayFloatingIceCarryingAnim));
	gMessageRouter->Subscribe(&Message::DodoRiderDied, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderDied));
	gMessageRouter->Subscribe(&Message::DodoriderJumpIntoRiver, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoriderJumpIntoRiver));
	gMessageRouter->Subscribe(&Message::DodoRiderLanding, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderLanding));
	gMessageRouter->Subscribe(&Message::DodoRiderDying, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderDying));
	gMessageRouter->Subscribe(&Message::DodoRiderDiedForIntro, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderDiedForIntro));
	gMessageRouter->Subscribe(&Message::DodoRiderRunOutBorderWorning, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderRunOutBorderWorning));
	gMessageRouter->Subscribe(&Message::SnakeAdd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeAdd));
	gMessageRouter->Subscribe(&Message::SnakeHeadHitBody, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeHeadHitBody));
	gMessageRouter->Subscribe(&Message::SnakeHitBlock, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeHitBlock));
	gMessageRouter->Subscribe(&Message::SnakeRunOutBorder, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeRunOutBorder));
	gMessageRouter->Subscribe(&Message::SnakeRunOutBorderWorning, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeRunOutBorderWorning));
	gMessageRouter->Subscribe(&Message::SnakeSlowDown, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeSlowDown));
	gMessageRouter->Subscribe(&Message::IntroNarrativeStarted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnIntroNarrativeStarted));
	gMessageRouter->Subscribe(&Message::ChallengeModuleGameplayEnded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnChallengeModuleGameplayEnded));
	gMessageRouter->Subscribe(&Message::StarLevelChallengeStart, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStarLevelChallengeStart));
	gMessageRouter->Subscribe(&Message::StarLevelChallengeCancel, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStarLevelChallengeCancel));
	gMessageRouter->Subscribe(&Message::StartGameButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStartGameButtonPressed));
	gMessageRouter->Subscribe(&Message::RefreshStorePlantGift, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshStorePlantGift));
	gMessageRouter->Subscribe(&Message::ShowNextRechargeNode, Sexy::MakeDelegate(*this, &LMMessageRouter::OnShowNextRechargeNode));
	gMessageRouter->Subscribe(&Message::WorldMapWorldLoaded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWorldMapWorldLoaded));
	gMessageRouter->Subscribe(&Message::UniverseMapOpened, Sexy::MakeDelegate(*this, &LMMessageRouter::OnUniverseMapOpened));
	gMessageRouter->Subscribe(&Message::VaseBreakerEndlessWaveComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnVaseBreakerEndlessWaveComplete));
	gMessageRouter->Subscribe(&Message::LevelRewardDropped, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLevelRewardDropped));
	gMessageRouter->Subscribe(&Message::CardPlayClose, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCardPlayClose));
	gMessageRouter->Subscribe(&Message::OutroNarrativeStarted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOutroNarrativeStarted));
	gMessageRouter->Subscribe(&Message::ViewBoardOrZombiesButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnViewBoardOrZombiesButtonPressed));
	gMessageRouter->Subscribe(&Message::HugeWave, Sexy::MakeDelegate(*this, &LMMessageRouter::OnHugeWave));
	gMessageRouter->Subscribe(&Message::FinalWave, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFinalWave));
	gMessageRouter->Subscribe(&Message::WaveStartCreatZombieEnd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWaveStartCreatZombieEnd));
	gMessageRouter->Subscribe(&Message::WorldMapLoadComplete, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWorldMapLoadComplete));
	gMessageRouter->Subscribe(&Message::WorldMapTutorialFinished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWorldMapTutorialFinished));
	gMessageRouter->Subscribe(&Message::CheckMapChooseDialog, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCheckMapChooseDialog));
	gMessageRouter->Subscribe(&Message::CheckValidChooseDialog, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCheckValidChooseDialog));
	gMessageRouter->Subscribe(&Message::PopAllButtonsState, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPopAllButtonsState));
	gMessageRouter->Subscribe(&Message::ZombieWarningEffectStarted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieWarningEffectStarted));
	gMessageRouter->Subscribe(&Message::MissTarget, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissTarget));
	gMessageRouter->Subscribe(&Message::FirstTreasureYetiSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFirstTreasureYetiSpawned));
	gMessageRouter->Subscribe(&Message::TreasureYetiSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTreasureYetiSpawned));
	gMessageRouter->Subscribe(&Message::TreasureYetiTutorialFailed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTreasureYetiTutorialFailed));
	gMessageRouter->Subscribe(&Message::TreasureYetiRemoved, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTreasureYetiRemoved));
	gMessageRouter->Subscribe(&Message::TreasureYetiDefeated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTreasureYetiDefeated));
	gMessageRouter->Subscribe(&Message::BossShowProgressMeter, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossShowProgressMeter));
	gMessageRouter->Subscribe(&Message::BossChangePhase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossChangePhase));
	gMessageRouter->Subscribe(&Message::BossFlashDamage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossFlashDamage));
	gMessageRouter->Subscribe(&Message::BeachWaveChangeColor, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBeachWaveChangeColor));
	gMessageRouter->Subscribe(&Message::PlantfoodCountChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodCountChanged));
	gMessageRouter->Subscribe(&Message::SetNextWaveVisible, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSetNextWaveVisible));
	gMessageRouter->Subscribe(&Message::SunBankMax, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunBankMax));
	gMessageRouter->Subscribe(&Message::SunSpent, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunSpent));
	gMessageRouter->Subscribe(&Message::TutorialFunnelEvent, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTutorialFunnelEvent));
	gMessageRouter->Subscribe(&Message::WishItem, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWishItem));
	gMessageRouter->Subscribe(&Message::BossPowerWin, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossPowerWin));
	gMessageRouter->Subscribe(&Message::ProgressMeterSetPercentage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProgressMeterSetPercentage));
	gMessageRouter->Subscribe(&Message::GatherPlantedPacketCount, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGatherPlantedPacketCount));
	gMessageRouter->Subscribe(&Message::TakePlantWeapon, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTakePlantWeapon));
	gMessageRouter->Subscribe(&Message::PatchEvent, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPatchEvent));
	gMessageRouter->Subscribe(&Message::NPCDrawed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNPCDrawed));
	gMessageRouter->Subscribe(&Message::DangerRoomCardPurchased, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomCardPurchased));
	gMessageRouter->Subscribe(&Message::RowMissWalrus, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRowMissWalrus));
	gMessageRouter->Subscribe(&Message::ColMissWalrus, Sexy::MakeDelegate(*this, &LMMessageRouter::OnColMissWalrus));
	gMessageRouter->Subscribe(&Message::EliminateColorDisappear, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEliminateColorDisappear));
	gMessageRouter->Subscribe(&Message::EliminateFenceDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEliminateFenceDestroyed));
	gMessageRouter->Subscribe(&Message::zombossMechTakeDamage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnzombossMechTakeDamage));
	gMessageRouter->Subscribe(&Message::EliminateBlocked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEliminateBlocked));
	gMessageRouter->Subscribe(&Message::GameCenterAuthenticationChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameCenterAuthenticationChanged));
	gMessageRouter->Subscribe(&Message::EliminateShieldDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEliminateShieldDestroyed));
	gMessageRouter->Subscribe(&Message::BuyItemOK, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBuyItemOK));
	gMessageRouter->Subscribe(&Message::BuyItemCancel, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBuyItemCancel));
	gMessageRouter->Subscribe(&Message::DownloaderCompleted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDownloaderCompleted));
	gMessageRouter->Subscribe(&Message::CursorDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCursorDestroyed));
	gMessageRouter->Subscribe(&Message::PowerupWarning, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupWarning));
	gMessageRouter->Subscribe(&Message::PlantfoodGrabbed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodGrabbed));
	gMessageRouter->Subscribe(&Message::PlantfoodGrabbedWhenFull, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodGrabbedWhenFull));
	gMessageRouter->Subscribe(&Message::CoinCurrencySpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinCurrencySpawned));
	gMessageRouter->Subscribe(&Message::PlantfoodSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodSpawned));
	gMessageRouter->Subscribe(&Message::PlantUpgradeSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUpgradeSpawned));
	gMessageRouter->Subscribe(&Message::GemFakeSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemFakeSpawned));
	gMessageRouter->Subscribe(&Message::CoinSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinSpawned));
	gMessageRouter->Subscribe(&Message::CoinFakeSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinFakeSpawned));
	gMessageRouter->Subscribe(&Message::SeedPacketPlanted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSeedPacketPlanted));
	gMessageRouter->Subscribe(&Message::PlantPlanted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantPlanted));
	gMessageRouter->Subscribe(&Message::ZombiePlanted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombiePlanted));
	gMessageRouter->Subscribe(&Message::CursorAdded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCursorAdded));
	gMessageRouter->Subscribe(&Message::SunSpawnedFromSky, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunSpawnedFromSky));
	gMessageRouter->Subscribe(&Message::ProgressMeterSetCurrentDisplayPercentage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProgressMeterSetCurrentDisplayPercentage));
	gMessageRouter->Subscribe(&Message::PlantCostChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantCostChanged));
	gMessageRouter->Subscribe(&Message::PlantAdded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantAdded));
	gMessageRouter->Subscribe(&Message::BoardRegionResized, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBoardRegionResized));
	gMessageRouter->Subscribe(&Message::BombTriggered, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBombTriggered));
	gMessageRouter->Subscribe(&Message::CollectableTryToCollect, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableTryToCollect));
	gMessageRouter->Subscribe(&Message::CollectableExpired, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableExpired));
	gMessageRouter->Subscribe(&Message::CollectableCollectionStarted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableCollectionStarted));
	gMessageRouter->Subscribe(&Message::CollectableCollectionFinished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableCollectionFinished));
	gMessageRouter->Subscribe(&Message::CollectableSeedRainFinished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableSeedRainFinished));
	gMessageRouter->Subscribe(&Message::NPCFinishedEntering, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNPCFinishedEntering));
	gMessageRouter->Subscribe(&Message::NPCFinishedExiting, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNPCFinishedExiting));
	gMessageRouter->Subscribe(&Message::GameObjectSerializedIn, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameObjectSerializedIn));
	gMessageRouter->Subscribe(&Message::PuddleSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPuddleSpawned));
	gMessageRouter->Subscribe(&Message::BrainDie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBrainDie));
	gMessageRouter->Subscribe(&Message::GravestoneCreated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGravestoneCreated));
	gMessageRouter->Subscribe(&Message::GravestoneDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGravestoneDestroyed));
	gMessageRouter->Subscribe(&Message::GridItemPlantConditionTargetKilled, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGridItemPlantConditionTargetKilled));
	gMessageRouter->Subscribe(&Message::RailcartMoved, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRailcartMoved));
	gMessageRouter->Subscribe(&Message::CollectableSpawnedFromVase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCollectableSpawnedFromVase));
	gMessageRouter->Subscribe(&Message::VaseBroken, Sexy::MakeDelegate(*this, &LMMessageRouter::OnVaseBroken));
	gMessageRouter->Subscribe(&Message::MowerDie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMowerDie));
	gMessageRouter->Subscribe(&Message::MowerTriggered, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMowerTriggered));
	gMessageRouter->Subscribe(&Message::MowerCreated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMowerCreated));
	gMessageRouter->Subscribe(&Message::MowerInitialized, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMowerInitialized));
	gMessageRouter->Subscribe(&Message::ZombieMowed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieMowed));
	gMessageRouter->Subscribe(&Message::MowerLaunched, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMowerLaunched));
	gMessageRouter->Subscribe(&Message::LineUnlock, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLineUnlock));
	gMessageRouter->Subscribe(&Message::ToturiIgnore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnToturiIgnore));
	gMessageRouter->Subscribe(&Message::CoinUse, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinUse));
	gMessageRouter->Subscribe(&Message::GateUnLock, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGateUnLock));
	gMessageRouter->Subscribe(&Message::PlantUnLockByStar, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUnLockByStar));
	gMessageRouter->Subscribe(&Message::MissionUnlock, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissionUnlock));
	gMessageRouter->Subscribe(&Message::Gift, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGift));
	gMessageRouter->Subscribe(&Message::Fake, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFake));
	gMessageRouter->Subscribe(&Message::GetFreeGems, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetFreeGems));
	gMessageRouter->Subscribe(&Message::GetRechargeGems, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetRechargeGems));
	gMessageRouter->Subscribe(&Message::EventPurchase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnEventPurchase));
	gMessageRouter->Subscribe(&Message::GetGachaReward, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetGachaReward));
	gMessageRouter->Subscribe((void (*)(std::string const&, int))&Message::PlantLevelUp, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantLevelUp));
	gMessageRouter->Subscribe(&Message::GemCompensation, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemCompensation));
	gMessageRouter->Subscribe(&Message::MissionStart, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissionStart));
	gMessageRouter->Subscribe(&Message::MissionGemUse, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissionGemUse));
	gMessageRouter->Subscribe(&Message::ChargePay, Sexy::MakeDelegate(*this, &LMMessageRouter::OnChargePay));
	gMessageRouter->Subscribe(&Message::OpenUI, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOpenUI));
	gMessageRouter->Subscribe(&Message::GetReward, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetReward));
	gMessageRouter->Subscribe(&Message::PlayerStarFlow, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlayerStarFlow));
	gMessageRouter->Subscribe(&Message::DLCRecord, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDLCRecord));
	gMessageRouter->Subscribe(&Message::PlantPackageBuy, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantPackageBuy));
	gMessageRouter->Subscribe(&Message::PlantTrialBuy, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantTrialBuy));
	gMessageRouter->Subscribe(&Message::Decompress, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDecompress));
	gMessageRouter->Subscribe(&Message::GameLoad, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameLoad));
	gMessageRouter->Subscribe(&Message::GameCharge, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGameCharge));
	gMessageRouter->Subscribe(&Message::ChooseUpdateResult, Sexy::MakeDelegate(*this, &LMMessageRouter::OnChooseUpdateResult));
	gMessageRouter->Subscribe(&Message::DownloadUpdateVersion, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDownloadUpdateVersion));
	gMessageRouter->Subscribe(&Message::InstallUpdateVersion, Sexy::MakeDelegate(*this, &LMMessageRouter::OnInstallUpdateVersion));
	gMessageRouter->Subscribe(&Message::MsgError, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMsgError));
	gMessageRouter->Subscribe(&Message::LoginiCloudServerFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLoginiCloudServerFinish));
	gMessageRouter->Subscribe(&Message::SyncProfileSummaryFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSyncProfileSummaryFinish));
	gMessageRouter->Subscribe(&Message::SyncProfileToServerFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSyncProfileToServerFinish));
	gMessageRouter->Subscribe(&Message::SyncProfileFromServerFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSyncProfileFromServerFinish));
	gMessageRouter->Subscribe(&Message::ProcessRedPackLeaderBoardInfo, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProcessRedPackLeaderBoardInfo));
	gMessageRouter->Subscribe(&Message::OakArrowTouch, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakArrowTouch));
	gMessageRouter->Subscribe(&Message::OakArrowHitted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakArrowHitted));
	gMessageRouter->Subscribe(&Message::ZombieInOcean, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieInOcean));
	gMessageRouter->Subscribe(&Message::ZombieDied, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieDied));
	gMessageRouter->Subscribe(&Message::PlantDied, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantDied));
	gMessageRouter->Subscribe(&Message::PlantDiedBy, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantDiedBy));
	gMessageRouter->Subscribe(&Message::PlantPlantfooded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantPlantfooded));
	gMessageRouter->Subscribe(&Message::PlantAttacked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantAttacked));
	gMessageRouter->Subscribe(&Message::PlantSmashedToDeath, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantSmashedToDeath));
	gMessageRouter->Subscribe(&Message::PlantConvertedToProjectile, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantConvertedToProjectile));
	gMessageRouter->Subscribe(&Message::PlantFoodEnd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantFoodEnd));
	gMessageRouter->Subscribe(&Message::PlantDestory, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantDestory));
	gMessageRouter->Subscribe(&Message::PlantIcecubed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantIcecubed));
	gMessageRouter->Subscribe(&Message::PlantFrost, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantFrost));
	gMessageRouter->Subscribe(&Message::AcornProjectileDestoryed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAcornProjectileDestoryed));
	gMessageRouter->Subscribe(&Message::MissileDropped, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissileDropped));
	gMessageRouter->Subscribe(&Message::FireGourdIsHit, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFireGourdIsHit));
	gMessageRouter->Subscribe(&Message::HurrikaleWind, Sexy::MakeDelegate(*this, &LMMessageRouter::OnHurrikaleWind));
	gMessageRouter->Subscribe(&Message::LilyPadDied, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLilyPadDied));
	gMessageRouter->Subscribe(&Message::PlantUpgraded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUpgraded));
	gMessageRouter->Subscribe(&Message::StreetLampSheep, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStreetLampSheep));
	gMessageRouter->Subscribe(&Message::NotifyWhenChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNotifyWhenChanged));
	gMessageRouter->Subscribe(&Message::SunProducedByPlant, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunProducedByPlant));
	gMessageRouter->Subscribe(&Message::TangleKelpSwallowedZombie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTangleKelpSwallowedZombie));
	gMessageRouter->Subscribe(&Message::NoticeMainUI, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNoticeMainUI));
	gMessageRouter->Subscribe(&Message::DisplayLevelSelect, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDisplayLevelSelect));
	gMessageRouter->Subscribe(&Message::DisplaySelectButton, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDisplaySelectButton));
	gMessageRouter->Subscribe(&Message::PlantfoodUsed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodUsed));
	gMessageRouter->Subscribe(&Message::ToolAppliedPlantfood, Sexy::MakeDelegate(*this, &LMMessageRouter::OnToolAppliedPlantfood));
	gMessageRouter->Subscribe(&Message::ToolAppliedPlantfoodToGridItem, Sexy::MakeDelegate(*this, &LMMessageRouter::OnToolAppliedPlantfoodToGridItem));
	gMessageRouter->Subscribe(&Message::PlantfoodPurchased, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantfoodPurchased));
	gMessageRouter->Subscribe(&Message::WavesNotify, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWavesNotify));
	gMessageRouter->Subscribe(&Message::BindAskForMerge, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBindAskForMerge));
	gMessageRouter->Subscribe(&Message::UpdateAccountId, Sexy::MakeDelegate(*this, &LMMessageRouter::OnUpdateAccountId));
	gMessageRouter->Subscribe(&Message::CoinCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinCurrencyChanged));
	gMessageRouter->Subscribe(&Message::StarCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStarCurrencyChanged));
	gMessageRouter->Subscribe(&Message::LeafCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnLeafCurrencyChanged));
	gMessageRouter->Subscribe(&Message::ItemPurchasedFromStore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnItemPurchasedFromStore));
	gMessageRouter->Subscribe(&Message::CoinsPurchasedFromStore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinsPurchasedFromStore));
	gMessageRouter->Subscribe(&Message::KeygatePurchasedFromStore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnKeygatePurchasedFromStore));
	gMessageRouter->Subscribe(&Message::StargatePurchasedFromStore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStargatePurchasedFromStore));
	gMessageRouter->Subscribe(&Message::CartInstanceEvent, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCartInstanceEvent));
	gMessageRouter->Subscribe(&Message::StarCompleted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStarCompleted));
	gMessageRouter->Subscribe(&Message::GemCurrencyChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemCurrencyChanged));
	gMessageRouter->Subscribe(&Message::GemCurrencyAdd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemCurrencyAdd));
	gMessageRouter->Subscribe(&Message::GemsPurchasedFromStore, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemsPurchasedFromStore));
	gMessageRouter->Subscribe(&Message::CloseCurrentGemProductNotice, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCloseCurrentGemProductNotice));
	gMessageRouter->Subscribe(&Message::PlantUnlocked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUnlocked));
	gMessageRouter->Subscribe(&Message::ProfileIconPictureTaken, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileIconPictureTaken));
	gMessageRouter->Subscribe(&Message::ZombieFlicked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieFlicked));
	gMessageRouter->Subscribe(&Message::PowerupSelected, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupSelected));
	gMessageRouter->Subscribe(&Message::PowerupActivated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupActivated));
	gMessageRouter->Subscribe(&Message::PowerupDeactivated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupDeactivated));
	gMessageRouter->Subscribe(&Message::PowerupDeselected, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupDeselected));
	gMessageRouter->Subscribe(&Message::PowerupEquipped, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPowerupEquipped));
	gMessageRouter->Subscribe(&Message::ZombiePinched, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombiePinched));
	gMessageRouter->Subscribe(&Message::ProfileSummarySelectResult, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileSummarySelectResult));
	gMessageRouter->Subscribe(&Message::RedPackPurchased, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRedPackPurchased));
	gMessageRouter->Subscribe(&Message::DodoriderKilled, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoriderKilled));
	gMessageRouter->Subscribe(&Message::SpawnRiverEntity, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSpawnRiverEntity));
	gMessageRouter->Subscribe(&Message::RiverEntityCloseToEdge, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRiverEntityCloseToEdge));
	gMessageRouter->Subscribe(&Message::SpawnDodoRider, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSpawnDodoRider));
	gMessageRouter->Subscribe(&Message::StarvingChomperEatDodorider, Sexy::MakeDelegate(*this, &LMMessageRouter::OnStarvingChomperEatDodorider));
	gMessageRouter->Subscribe(&Message::DodoRiderGoWithFloatingIce, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDodoRiderGoWithFloatingIce));
	gMessageRouter->Subscribe(&Message::RiverCrossingHandleTouch, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRiverCrossingHandleTouch));
	gMessageRouter->Subscribe(&Message::SeedPacketTypeChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSeedPacketTypeChanged));
	gMessageRouter->Subscribe(&Message::PlantShoveled, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantShoveled));
	gMessageRouter->Subscribe(&Message::SunProducedByShovel, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunProducedByShovel));
	gMessageRouter->Subscribe(&Message::SnakeHandleTouchState, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSnakeHandleTouchState));
	gMessageRouter->Subscribe(&Message::SpeedChangeButtonPressed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSpeedChangeButtonPressed));
	gMessageRouter->Subscribe(&Message::ChallengeFailed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnChallengeFailed));
	gMessageRouter->Subscribe(&Message::RefreshOtherLevelButtons, Sexy::MakeDelegate(*this, &LMMessageRouter::OnRefreshOtherLevelButtons));
	gMessageRouter->Subscribe(&Message::TideChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnTideChanged));
	gMessageRouter->Subscribe(&Message::ToggleOverrideSet, Sexy::MakeDelegate(*this, &LMMessageRouter::OnToggleOverrideSet));
	gMessageRouter->Subscribe(&Message::NewWaveStarting, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNewWaveStarting));
	gMessageRouter->Subscribe(&Message::FlagWaveTriggered, Sexy::MakeDelegate(*this, &LMMessageRouter::OnFlagWaveTriggered));
	gMessageRouter->Subscribe(&Message::ProgressMeterSetFlagCount, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProgressMeterSetFlagCount));
	gMessageRouter->Subscribe(&Message::HugeWaveComing, Sexy::MakeDelegate(*this, &LMMessageRouter::OnHugeWaveComing));
	gMessageRouter->Subscribe(&Message::WorldMapSwitchedWorlds, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWorldMapSwitchedWorlds));
	gMessageRouter->Subscribe(&Message::KillChooseDialog, Sexy::MakeDelegate(*this, &LMMessageRouter::OnKillChooseDialog));
	gMessageRouter->Subscribe(&Message::SandstormSpawned, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSandstormSpawned));
	gMessageRouter->Subscribe(&Message::SandstormDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSandstormDestroyed));
	gMessageRouter->Subscribe(&Message::NoticeZombieWarning, Sexy::MakeDelegate(*this, &LMMessageRouter::OnNoticeZombieWarning));
	gMessageRouter->Subscribe(&Message::ZombieBlown, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieBlown));
	gMessageRouter->Subscribe(&Message::ExplorerTorchExtinguished, Sexy::MakeDelegate(*this, &LMMessageRouter::OnExplorerTorchExtinguished));
	gMessageRouter->Subscribe(&Message::GargantuarDefeated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGargantuarDefeated));
	gMessageRouter->Subscribe(&Message::ZombieIceAgeChiefSpwanWind, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieIceAgeChiefSpwanWind));
	gMessageRouter->Subscribe(&Message::CheckInvisibleZombie, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCheckInvisibleZombie));
	gMessageRouter->Subscribe(&Message::ZombieTossed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieTossed));
	gMessageRouter->Subscribe(&Message::BossSetPhaseCount, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossSetPhaseCount));
	gMessageRouter->Subscribe(&Message::BossSetCurrentPhase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossSetCurrentPhase));
	gMessageRouter->Subscribe(&Message::BossSetAbsoluteFillPercentage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossSetAbsoluteFillPercentage));
	gMessageRouter->Subscribe(&Message::BossSetPhasePercentage, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBossSetPhasePercentage));
	gMessageRouter->Subscribe(&Message::ZombieAddedToBoard, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieAddedToBoard));
	gMessageRouter->Subscribe(&Message::ZombieRiseFromGround, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieRiseFromGround));
	gMessageRouter->Subscribe(&Message::ZombieDestroyed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieDestroyed));
	gMessageRouter->Subscribe(&Message::ZombieDropHead, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieDropHead));
	gMessageRouter->Subscribe(&Message::ZombieDropLoot, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieDropLoot));
	gMessageRouter->Subscribe(&Message::ZombieCloseToHouse, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieCloseToHouse));
	gMessageRouter->Subscribe(&Message::SunClicked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunClicked));
	gMessageRouter->Subscribe(&Message::CoinCurrencyFakeBanked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnCoinCurrencyFakeBanked));
	gMessageRouter->Subscribe(&Message::GemCurrencyFakeBanked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemCurrencyFakeBanked));
	gMessageRouter->Subscribe(&Message::SunChanged, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunChanged));
	gMessageRouter->Subscribe(&Message::SunBanked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunBanked));
	gMessageRouter->Subscribe(&Message::GemCurrencyBanked, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGemCurrencyBanked));
	gMessageRouter->Subscribe(&Message::SunAdd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnSunAdd));
	gMessageRouter->Subscribe(&Message::AvatarPiecesAdd, Sexy::MakeDelegate(*this, &LMMessageRouter::OnAvatarPiecesAdd));
	gMessageRouter->Subscribe(&Message::GatherPlantingRestrictions, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGatherPlantingRestrictions));
	gMessageRouter->Subscribe(&Message::GatherPlantlessPlantingRestrictions, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGatherPlantlessPlantingRestrictions));
	gMessageRouter->Subscribe(&Message::BlockGravestoneSpawning, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBlockGravestoneSpawning));
	gMessageRouter->Subscribe(&Message::ConveyorAddSeed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnConveyorAddSeed));
	gMessageRouter->Subscribe(&Message::ConveyorRemoveSeed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnConveyorRemoveSeed));
	gMessageRouter->Subscribe(&Message::DangerRoomLevelEnded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomLevelEnded));
	gMessageRouter->Subscribe(&Message::PlantUnlockFragment, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUnlockFragment));
	gMessageRouter->Subscribe(&Message::MissionGemsUse, Sexy::MakeDelegate(*this, &LMMessageRouter::OnMissionGemsUse));
	gMessageRouter->Subscribe(&Message::ItemPurchase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnItemPurchase));
	gMessageRouter->Subscribe(&Message::ItemCoinPurchase, Sexy::MakeDelegate(*this, &LMMessageRouter::OnItemCoinPurchase));
	gMessageRouter->Subscribe(&Message::ItemExChange, Sexy::MakeDelegate(*this, &LMMessageRouter::OnItemExChange));
	gMessageRouter->Subscribe(&Message::DangerRoomFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomFinish));
	gMessageRouter->Subscribe(&Message::DangerRoomWaveFinish, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomWaveFinish));
	gMessageRouter->Subscribe(&Message::DangerRoomWaveStart, Sexy::MakeDelegate(*this, &LMMessageRouter::OnDangerRoomWaveStart));
	gMessageRouter->Subscribe(&Message::GetDangerRoomLootReward, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGetDangerRoomLootReward));
	gMessageRouter->Subscribe(&Message::GoldCanOpen, Sexy::MakeDelegate(*this, &LMMessageRouter::OnGoldCanOpen));
	gMessageRouter->Subscribe(&Message::BuyTimeMetrics, Sexy::MakeDelegate(*this, &LMMessageRouter::OnBuyTimeMetrics));
	gMessageRouter->Subscribe(&Message::OakShootTouch, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakShootTouch));
	gMessageRouter->Subscribe(&Message::OakHeadShoot, Sexy::MakeDelegate(*this, &LMMessageRouter::OnOakHeadShoot));
	gMessageRouter->Subscribe(&Message::PlantDamageTaken, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantDamageTaken));
	gMessageRouter->Subscribe(&Message::PlantAbsorbed, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantAbsorbed));
	gMessageRouter->Subscribe(&Message::PuffshroomGotPlantfood, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPuffshroomGotPlantfood));
	gMessageRouter->Subscribe(&Message::ProfileCreated, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileCreated));
	gMessageRouter->Subscribe(&Message::ProfileAboutToBeDeleted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnProfileAboutToBeDeleted));
	gMessageRouter->Subscribe(&Message::PlantTouch, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantTouch));
	gMessageRouter->Subscribe(&Message::PlantUpgradeTouch, Sexy::MakeDelegate(*this, &LMMessageRouter::OnPlantUpgradeTouch));
	gMessageRouter->Subscribe(&Message::WaveStarted, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWaveStarted));
	gMessageRouter->Subscribe(&Message::WaveEnded, Sexy::MakeDelegate(*this, &LMMessageRouter::OnWaveEnded));
	gMessageRouter->Subscribe(&Message::ZombieDamageTaken, Sexy::MakeDelegate(*this, &LMMessageRouter::OnZombieDamageTaken));
}

void LMMessageRouter::Subscribe(void* i_message, int i_handler)
{
	m_handlers[i_message].push_back(i_handler);
}

void LMMessageRouter::Unsubscribe(void* i_message, int i_handler)
{
	std::vector<int>& handlers = m_handlers[i_message];
	std::vector<int>::iterator it = std::find(handlers.begin(), handlers.end(), i_handler);
	if (it != handlers.end())
		handlers.erase(it);
}

/////////////// Message handlers ///////////////

void LMMessageRouter::OnBrainDie(GridItemBrain* i_gridItemBrain)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BrainDie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemBrain, "GridItemBrain");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGameLoad(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameLoad];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGameLost()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameLost];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnHugeWave()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::HugeWave];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnMowerDie(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MowerDie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnMsgError(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MsgError];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeAdd()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeAdd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunSpent(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunSpent];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushInt(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnWishItem(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WishItem];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBuyItemOK(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BuyItemOK];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnChargePay(std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ChargePay];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnDLCRecord(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DLCRecord];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFinalWave()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FinalWave];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameBegin()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameBegin];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameReady()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameReady];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameStart()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameStart];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGetReward(std::string const& i_name, std::string const& i_name2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetReward];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushString(i_name2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnNPCDrawed(Sexy::Graphics* i_graphics)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NPCDrawed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_graphics, "Graphics");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantDied(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantDied];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantFire()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantFire];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunBanked(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunBanked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnWaveEnded(int i_value, WaveType::WaveType i_waveType, bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WaveEnded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushUserType(i_waveType);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnClearBoard()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ClearBoard];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDecompress(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::Decompress];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGameCharge(std::string const& i_name, std::string const& i_name2, std::string const& i_name3)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameCharge];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushString(i_name2);
		PushString(i_name3);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnGamePaused()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GamePaused];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGateUnLock(MapEventItem const* i_mapEventItem, std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GateUnLock];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_mapEventItem, "MapEventItem");
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnLevelEnded()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LevelEnded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnLineUnlock(MapEventItem const* i_mapEventItem, std::string& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LineUnlock];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_mapEventItem, "MapEventItem");
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnMissTarget()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissTarget];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPatchEvent(std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PatchEvent];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushInt(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantAdded(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantAdded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantFrost(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantFrost];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantTouch(Sexy::Point const& i_point)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantTouch];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Point");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSunBankMax(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunBankMax];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSunChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSunClicked(CollectableSun* i_collectableSun, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunClicked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableSun, "CollectableSun");
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnTmallClick()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TmallClick];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnVaseBroken(GridItemVase* i_gridItemVase)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::VaseBroken];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemVase, "GridItemVase");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieDied(Zombie* i_zombie, DamageInfo const* i_damageInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieDied];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		PushUserType(i_damageInfo, "DamageInfo");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnCoinSpawned(CollectableCoin* i_collectableCoin)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableCoin, "CollectableCoin");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCursorAdded(BaseCursor* i_baseCursor)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CursorAdded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_baseCursor, "BaseCursor");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGetFreeGems(std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetFreeGems];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnGoldCanOpen(TreasurePool const* i_treasurePool, std::vector<TreasureReward const*, std::allocator<TreasureReward const*> >& i_treasureReward)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GoldCanOpen];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_treasurePool, "TreasurePool");
		PushUserType(i_treasureReward);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnLilyPadDied(GridItemLilyPad* i_gridItemLilyPad)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LilyPadDied];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemLilyPad, "GridItemLilyPad");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakArrowAdd()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakArrowAdd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlantDiedBy(Plant* i_plant, bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantDiedBy];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnReviveClose()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReviveClose];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnTideChanged(TideModule const* i_tideModule)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TideChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_tideModule, "TideModule");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnWaveStarted(int i_value, WaveType::WaveType i_waveType, bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WaveStarted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushUserType(i_waveType);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnWavesNotify(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WavesNotify];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieBlown(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieBlown];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieMowed(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieMowed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnAppLostFocus()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AppLostFocus];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBombUnlocked()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BombUnlocked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossPowerWin(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossPowerWin];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGameUnpaused()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameUnpaused];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnItemExChange(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ItemExChange];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnItemPurchase(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ItemPurchase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnMissionStart(std::string const& i_name, std::string const& i_name2, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissionStart];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushString(i_name2);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnMowerCreated(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MowerCreated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnNoticeMainUI(AccessoryContent* i_accessoryContent)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NoticeMainUI];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_accessoryContent, "AccessoryContent");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakHeadShoot(Sexy::SexyVector3 const& i_sexyVector3)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakHeadShoot];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_sexyVector3);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantDestory(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantDestory];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantFoodEnd(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantFoodEnd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantLevelUp(std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)(void (*)(std::string const&, int))&Message::PlantLevelUp];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantPlanted(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantPlanted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlayerLogout()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlayerLogout];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnToturiIgnore(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ToturiIgnore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieTossed(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieTossed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBombTriggered(Bomb* i_bomb)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BombTriggered];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_bomb, "Bomb");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBuyItemCancel(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BuyItemCancel];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCardPlayClose()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CardPlayClose];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnColMissWalrus(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ColMissWalrus];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDodoRiderDied()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderDied];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnEliminateOnce()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EliminateOnce];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnEventPurchase(EventMetrics* i_eventMetrics, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EventPurchase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_eventMetrics, "EventMetrics");
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnGameplayEnded()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameplayEnded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnHurrikaleWind(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::HurrikaleWind];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnLevelStarting()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LevelStarting];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnMissionFinish()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissionFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnMissionGemUse(std::string const& i_name, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissionGemUse];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnMissionUnlock(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissionUnlock];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnMowerLaunched(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MowerLaunched];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakArrowTouch(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakArrowTouch];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakShootTouch(Sexy::Point const& i_point)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakShootTouch];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Sexy::Point");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantAbsorbed(Sexy::Point const& i_point, float i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantAbsorbed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Sexy::Point");
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantAttacked(Plant* i_plant, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantAttacked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnPlantIcecubed(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantIcecubed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantShoveled(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantShoveled];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantTrialBuy(int i_value, std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantTrialBuy];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantUnlocked(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUnlocked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantUpgraded(Plant* i_plant, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUpgraded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantfoodUsed(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodUsed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPuddleSpawned(BoardEntity* i_boardEntity)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PuddleSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_boardEntity, "BoardEntity");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRailcartMoved(GridItemRailcart* i_gridItemRailcart)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RailcartMoved];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemRailcart, "GridItemRailcart");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnReviveSucceed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReviveSucceed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRowMissWalrus(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RowMissWalrus];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeHitBlock()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeHitBlock];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSnakeSlowDown()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeSlowDown];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStarCompleted(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StarCompleted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieFlicked(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieFlicked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieInOcean(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieInOcean];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombiePinched(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombiePinched];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombiePlanted(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombiePlanted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnActionComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ActionComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnAppResumeFocus()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AppResumeFocus];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBananaLaunched()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BananaLaunched];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBananaSelected()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BananaSelected];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBuyTimeMetrics(std::vector<LogCacheInfo, std::allocator<LogCacheInfo> >& i_logCacheInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BuyTimeMetrics];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_logCacheInfo);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDodoRiderDying()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderDying];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnFireGourdIsHit(PlantFireGourd* i_plantFireGourd)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FireGourdIsHit];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plantFireGourd, "PlantFireGourd");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGemCurrencyAdd(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemCurrencyAdd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGemFakeSpawned(CollectableGemFake* i_collectableGemFake)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemFakeSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableGemFake, "CollectableGemFake");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGetGachaReward(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetGachaReward];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnHolonutWillDie()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::HolonutWillDie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnHugeWaveComing(bool i_flag, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::HugeWaveComing];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnMainMenuLoaded()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MainMenuLoaded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnMissileDropped(CarrotMissile* i_carrotMissile)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissileDropped];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_carrotMissile, "CarrotMissile");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnMissionGemsUse(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, bool i_flag, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MissionGemsUse];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		PushBool(i_flag);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnMowerTriggered(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MowerTriggered];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakArrowHitted(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakArrowHitted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantFoodStart()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantFoodStart];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlayerStarFlow(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlayerStarFlow];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPowerupWarning(BasePowerup* i_basePowerup)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupWarning];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_basePowerup, "BasePowerup");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProfileCreated(Sexy::RtWeakPtr<PlayerInfo> const& i_playerInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileCreated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_playerInfo);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSpawnDodoRider(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SpawnDodoRider];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTutorialFinish()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TutorialFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnZombieDropHead(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieDropHead];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieDropLoot(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieDropLoot];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnAvatarPiecesAdd(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AvatarPiecesAdd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnBindAskForMerge(Sexy::StructuredData const* i_structuredData)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BindAskForMerge];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_structuredData, "Sexy::StructuredData");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBossChangePhase()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossChangePhase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossFlashDamage()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossFlashDamage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBuyNewerPresent()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BuyNewerPresent];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnChallengeFailed(Challenge* i_challenge)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ChallengeFailed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_challenge, "Challenge");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCoinFakeSpawned(CollectableCoinFake* i_collectableCoinFake)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinFakeSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableCoinFake, "CollectableCoinFake");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnConveyorAddSeed(ConveyorAddSeedInstruction const& i_conveyorAddSeedInstruction)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ConveyorAddSeed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_conveyorAddSeedInstruction);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCursorDestroyed(BaseCursor* i_baseCursor)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CursorDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_baseCursor, "BaseCursor");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDangerRoomReady()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomReady];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDodoriderKilled(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoriderKilled];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDownloaderError()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DownloaderError];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnEnableGridItems()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EnableGridItems];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnForceReloadData()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ForceReloadData];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGemCompensation(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemCompensation];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGetRechargeGems(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetRechargeGems];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnGetUpdateReward()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetUpdateReward];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnNewWaveStarting(int i_value, WaveDefinition const* i_waveDefinition)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NewWaveStarting];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushUserType(i_waveDefinition, "WaveDefinition");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantPackageBuy(PlantPackage* i_plantPackage)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantPackageBuy];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plantPackage, "PlantPackage");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPowerupEquipped(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupEquipped];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPowerupSelected(BasePowerup* i_basePowerup)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupSelected];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_basePowerup, "BasePowerup");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProfileSelected()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileSelected];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRefreshCardData()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshCardData];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStreetLampSheep(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StreetLampSheep];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTakePlantWeapon(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TakePlantWeapon];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnUpdateAccountId(Sexy::StructuredData const* i_structuredData)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::UpdateAccountId];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_structuredData, "Sexy::StructuredData");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieDestroyed(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OntakeSpawnShield()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::takeSpawnShield];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnAccountIdChanged()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AccountIdChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCheckUpdateClick()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CheckUpdateClick];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDangerRoomFinish(std::vector<PlantInfo, std::allocator<PlantInfo> >& i_plantInfo, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plantInfo);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnDodoRiderLanding()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderLanding];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnEliminateBlocked(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EliminateBlocked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnExchangeComplete(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ExchangeComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnItemCoinPurchase(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ItemCoinPurchase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnKillChooseDialog(UIWidget* i_uIWidget)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::KillChooseDialog];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_uIWidget, "UIWidget");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnLuaNotifyGeneral(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LuaNotifyGeneral];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnMowerInitialized(LawnMower* i_lawnMower)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::MowerInitialized];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_lawnMower, "LawnMower");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantCostChanged(Plant* i_plant, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantCostChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantDamageTaken(Plant* i_plant, DamageInfo& i_damageInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantDamageTaken];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		PushUserType(i_damageInfo);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantPlantfooded(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantPlantfooded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantfoodGrabbed(CollectablePlantfood* i_collectablePlantfood)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodGrabbed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectablePlantfood, "CollectablePlantfood");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantfoodSpawned(CollectablePlantfood* i_collectablePlantfood)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectablePlantfood, "CollectablePlantfood");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPowerupActivated(BasePowerup* i_basePowerup, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupActivated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_basePowerup, "BasePowerup");
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnRedPackPurchased(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RedPackPurchased];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSandstormSpawned(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SandstormSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeHeadHitBody()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeHeadHitBody];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSpawnRiverEntity(RiverEntity* i_riverEntity)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SpawnRiverEntity];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_riverEntity, "RiverEntity");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStartGameOffLine()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StartGameOffLine];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OntakeFreezingWind()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::takeFreezingWind];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossSetPhaseCount(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossSetPhaseCount];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBuyItemPaySuccess()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BuyItemPaySuccess];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCardPlayBuyFinish()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CardPlayBuyFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCartInstanceEvent(MagentoProductProps* i_magentoProductProps)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CartInstanceEvent];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps, "MagentoProductProps");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFlagWaveTriggered(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FlagWaveTriggered];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGemCurrencyBanked(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemCurrencyBanked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGravestoneCreated(GridItemGravestone* i_gridItemGravestone)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GravestoneCreated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemGravestone, "GridItemGravestone");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnLevelLoadComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LevelLoadComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnNPCSpawnFakeCoins()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NPCSpawnFakeCoins];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnNotifyWhenChanged(PlantFramework* i_plantFramework, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NotifyWhenChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plantFramework, "PlantFramework");
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantUnLockByStar(int i_value, std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUnLockByStar];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantUpgradeTouch(Sexy::Point const& i_point)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUpgradeTouch];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Point");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPowerupDeselected(BasePowerup* i_basePowerup)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupDeselected];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_basePowerup, "BasePowerup");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnReadyForLawnItems()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReadyForLawnItems];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSeedPacketPlanted(SeedPacket* i_seedPacket)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SeedPacketPlanted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_seedPacket, "SeedPacket");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeRunOutBorder()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeRunOutBorder];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunIsInsufficient()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunIsInsufficient];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunSpawnedFromSky(CollectableSun* i_collectableSun)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunSpawnedFromSky];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableSun, "CollectableSun");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnToggleOverrideSet(std::string const& i_name, bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ToggleOverrideSet];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnUniverseMapOpened()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::UniverseMapOpened];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnZombieDamageTaken(Zombie* i_zombie, DamageInfo const& i_damageInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieDamageTaken];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		PushUserType(i_damageInfo);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnBoardRegionResized(BoardRegion* i_boardRegion)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BoardRegionResized];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_boardRegion, "BoardRegion");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnChooseUpdateResult(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ChooseUpdateResult];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCollectableExpired(Collectable* i_collectable)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableExpired];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectable, "Collectable");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnConveyorRemoveSeed(ConveyorRemoveSeedInstruction const& i_conveyorRemoveSeedInstruction)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ConveyorRemoveSeed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_conveyorRemoveSeedInstruction);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDangerRoomAwardGet(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomAwardGet];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushInt(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDisplayLevelSelect(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DisplayLevelSelect];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGargantuarDefeated(ZombieGargantuar* i_zombieGargantuar)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GargantuarDefeated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombieGargantuar, "ZombieGargantuar");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGemCurrencyChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnKeyCurrencyChanged()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::KeyCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnLevelRewardDropped()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LevelRewardDropped];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnNPCFinishedExiting(CrazyNPC* i_crazyNPC)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NPCFinishedExiting];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_crazyNPC, "CrazyNPC");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakArrowAutoReload()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakArrowAutoReload];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPauseButtonPressed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PauseButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlantfoodPurchased(std::string const& i_name, int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodPurchased];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnPopAllButtonsState()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PopAllButtonsState];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPowerupDeactivated(BasePowerup* i_basePowerup)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PowerupDeactivated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_basePowerup, "BasePowerup");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProfileListChanged()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileListChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnReadyForFuseLitEnd()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReadyForFuseLitEnd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnReflashStoreGiftUI()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReflashStoreGiftUI];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRefreshCurrentList()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshCurrentList];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSandstormDestroyed(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SandstormDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnServerTimeReceived()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ServerTimeReceived];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSetNextWaveVisible(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SetNextWaveVisible];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStartButtonPressed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StartButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStartPersistorLoad()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StartPersistorLoad];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunProducedByPlant(CollectableSun* i_collectableSun)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunProducedByPlant];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableSun, "CollectableSun");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieAddedToBoard(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieAddedToBoard];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieCloseToHouse(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieCloseToHouse];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBossSetCurrentPhase(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossSetCurrentPhase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnCoinCurrencyChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCoinCurrencySpawned(CollectableCoin* i_collectableCoin)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinCurrencySpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableCoin, "CollectableCoin");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnConveyorPickingSeed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ConveyorPickingSeed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDangerRoomWaveStart(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomWaveStart];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnDisplaySelectButton(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DisplaySelectButton];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDownloaderCompleted(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DownloaderCompleted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGravestoneDestroyed(GridItemGravestone* i_gridItemGravestone)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GravestoneDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItemGravestone, "GridItemGravestone");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnLeafCurrencyChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LeafCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnNPCFinishedEntering(CrazyNPC* i_crazyNPC)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NPCFinishedEntering];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_crazyNPC, "CrazyNPC");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnNoticeZombieWarning(int i_value, int i_value2, std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NoticeZombieWarning];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnPlantSmashedToDeath(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantSmashedToDeath];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantUnlockFragment(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUnlockFragment];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantUpgradeSpawned(CollectablePlantUpgrade* i_collectablePlantUpgrade)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantUpgradeSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectablePlantUpgrade, "CollectablePlantUpgrade");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStarCurrencyChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StarCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStartNewVersionGame()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StartNewVersionGame];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStreetLampApplyFood()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StreetLampApplyFood];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSunProducedByShovel(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunProducedByShovel];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTreasureYetiRemoved()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TreasureYetiRemoved];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnTreasureYetiSpawned()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TreasureYetiSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnTutorialFunnelEvent(unsigned long i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TutorialFunnelEvent];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnWorldMapWorldLoaded()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WorldMapWorldLoaded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnAppEnteredBackground()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AppEnteredBackground];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBeachWaveChangeColor(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BeachWaveChangeColor];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCheckInvisibleZombie(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CheckInvisibleZombie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCheckMapChooseDialog()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CheckMapChooseDialog];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDangerRoomLevelEnded(DangerRoomInfo const& i_dangerRoomInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomLevelEnded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_dangerRoomInfo);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDangerRoomWaveFinish(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomWaveFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnFetchVersionComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FetchVersionComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGetCoinsFromPlantBag()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetCoinsFromPlantBag];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnInstallUpdateVersion(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::InstallUpdateVersion];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnOakArrowManualReload()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OakArrowManualReload];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPurchaseDialogClosed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PurchaseDialogClosed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnShowNextRechargeNode()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ShowNextRechargeNode];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnToolAppliedPlantfood(PlantGroup* i_plantGroup)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ToolAppliedPlantfood];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plantGroup, "PlantGroup");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTreasureYetiDefeated()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TreasureYetiDefeated];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnWorldMapLoadComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WorldMapLoadComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnZombieRiseFromGround(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieRiseFromGround];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnAccessorySaleComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AccessorySaleComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossShowProgressMeter()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossShowProgressMeter];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDodoRiderDiedForIntro()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderDiedForIntro];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDownloadUpdateVersion(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DownloadUpdateVersion];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGachaTutorialFinished()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GachaTutorialFinished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGemCurrencyFakeBanked(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemCurrencyFakeBanked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnIntroNarrativeStarted()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::IntroNarrativeStarted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnNextWaveButtonPressed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NextWaveButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnOutroNarrativeStarted()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OutroNarrativeStarted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPersistorLoadComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PersistorLoadComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlantfoodButtonPrimed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodButtonPrimed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlantfoodCountChanged(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodCountChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushInt(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRefreshAvatarCardData()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshAvatarCardData];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRefreshStorePlantGift()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshStorePlantGift];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSeedPacketTypeChanged(SeedPacket* i_seedPacket)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SeedPacketTypeChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_seedPacket, "SeedPacket");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeHandleTouchState(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeHandleTouchState];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnzombossMechTakeDamage(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::zombossMechTakeDamage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBananaTappedOnCooldown()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BananaTappedOnCooldown];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossSetPhasePercentage(float i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossSetPhasePercentage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCheckValidChooseDialog()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CheckValidChooseDialog];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCoinCurrencyFakeBanked(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinCurrencyFakeBanked];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDodoriderJumpIntoRiver()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoriderJumpIntoRiver];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnDownloaderCompletedAll()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DownloaderCompletedAll];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameObjectSerializedIn(GameObject* i_gameObject)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameObjectSerializedIn];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gameObject, "GameObject");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGemsPurchasedFromStore(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GemsPurchasedFromStore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnItemPurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ItemPurchasedFromStore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps, "MagentoProductProps");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnNoticeAccessoryUIClose()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::NoticeAccessoryUIClose];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPuffshroomGotPlantfood(Sexy::Point const& i_point)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PuffshroomGotPlantfood];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Point");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRiverEntityCloseToEdge(RiverEntity* i_riverEntity)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RiverEntityCloseToEdge];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_riverEntity, "RiverEntity");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStartGameButtonPressed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StartGameButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnTakeImmediatePlantFood()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TakeImmediatePlantFood];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnWorldMapSwitchedWorlds(WorldData* i_worldData)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WorldMapSwitchedWorlds];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_worldData, "WorldData");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBlockGravestoneSpawning(Sexy::Point const& i_point, bool* i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BlockGravestoneSpawning];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Sexy::Point");
		PushUserType(i_flag, "bool");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnCoinsPurchasedFromStore(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinsPurchasedFromStore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCollectableTryToCollect(Collectable* i_collectable)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableTryToCollect];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectable, "Collectable");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDangerRoomCardPurchased(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DangerRoomCardPurchased];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushInt(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnEliminateColorDisappear(int i_value, int i_value2)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EliminateColorDisappear];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnEliminateFenceDestroyed(int i_value, int i_value2, int i_value3)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EliminateFenceDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		PushNumber(i_value3);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnFireSingleHandedRockets()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FireSingleHandedRockets];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGetDangerRoomLootReward(int i_value, int i_value2, std::vector<PlantInfo, std::allocator<PlantInfo> >& i_plantInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GetDangerRoomLootReward];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushNumber(i_value2);
		PushUserType(i_plantInfo);
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnLoginiCloudServerFinish(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LoginiCloudServerFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantGiftPaymentSuccess()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantGiftPaymentSuccess];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnProfileAboutToBeDeleted(Sexy::RtWeakPtr<PlayerInfo> const& i_playerInfo)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileAboutToBeDeleted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_playerInfo);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProfileIconPictureTaken(PlayerInfo const* i_playerInfo, Sexy::MemoryImage* i_memoryImage)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileIconPictureTaken];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_playerInfo, "PlayerInfo");
		PushUserType(i_memoryImage, "MemoryImage");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnRechargeCurrencyChanged()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RechargeCurrencyChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRefreshCurrentPlantList()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshCurrentPlantList];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStarLevelChallengeStart()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StarLevelChallengeStart];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStreetLampEndFoodEffect()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StreetLampEndFoodEffect];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnWaveStartCreatZombieEnd()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WaveStartCreatZombieEnd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnAcornProjectileDestoryed(AcornProjectile* i_acornProjectile)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::AcornProjectileDestoryed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_acornProjectile, "AcornProjectile");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnEliminateShieldDestroyed(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::EliminateShieldDestroyed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFirstTreasureYetiSpawned()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FirstTreasureYetiSpawned];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnFreeplantingCheatEnabled()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FreeplantingCheatEnabled];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGatherPlantedPacketCount(std::string const& i_name, int* i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GatherPlantedPacketCount];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushUserType(i_value, "int");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnPlantfoodGrabbedWhenFull(CollectablePlantfood* i_collectablePlantfood)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantfoodGrabbedWhenFull];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectablePlantfood, "CollectablePlantfood");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRefreshOtherLevelButtons(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshOtherLevelButtons];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRefreshSkillButtonRender()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RefreshSkillButtonRender];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnRiverCrossingHandleTouch(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RiverCrossingHandleTouch];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSnakeRunOutBorderWorning()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SnakeRunOutBorderWorning];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSpeedChangeButtonPressed(float i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::SpeedChangeButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStarLevelChallengeCancel()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StarLevelChallengeCancel];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSyncProfileSummaryFinish(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SyncProfileSummaryFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnWorldMapTutorialFinished()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::WorldMapTutorialFinished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnContentDownloaderFinished()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ContentDownloaderFinished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnExplorerTorchExtinguished(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ExplorerTorchExtinguished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "ZombieExplorer");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFreeplantingCheatDisabled()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FreeplantingCheatDisabled];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnKeygatePurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::KeygatePurchasedFromStore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps, "MagentoProductProps");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantGrowthAndDecayPaused()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantGrowthAndDecayPaused];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnProgressMeterSetFlagCount(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProgressMeterSetFlagCount];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnReadyForFlameExtinguished()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ReadyForFlameExtinguished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSyncProfileToServerFinish(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SyncProfileToServerFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTangleKelpSwallowedZombie(Zombie* i_zombie)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TangleKelpSwallowedZombie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_zombie, "Zombie");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnBattleStatementUIMouseDown()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::BattleStatementUIMouseDown];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnChangeStoreDisplayerButton()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ChangeStoreDisplayerButton];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCollectableSpawnedFromVase(Collectable* i_collectable)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableSpawnedFromVase];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectable, "Collectable");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDodoRiderGoWithFloatingIce(float i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderGoWithFloatingIce];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGatherPlantingRestrictions(Sexy::Point const& i_point, PlantType const* i_plantType, std::vector<PlantingReason, std::allocator<PlantingReason> >* i_plantingReason)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GatherPlantingRestrictions];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Sexy::Point");
		PushUserType(i_plantType, "PlantType");
		PushUserType(i_plantingReason, "std::vector<PlantingReason>");
		gLuaEngine->ExecuteByHandler(*it, 3);
	}
}

void LMMessageRouter::OnPlantConvertedToProjectile(Plant* i_plant)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantConvertedToProjectile];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_plant, "Plant");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnPlantGrowthAndDecayResumed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantGrowthAndDecayResumed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnProfileSummarySelectResult(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProfileSummarySelectResult];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProgressMeterSetPercentage(unsigned char i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProgressMeterSetPercentage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushInt(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnStargatePurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StargatePurchasedFromStore];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_magentoProductProps, "MagentoProductProps");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnTreasureYetiTutorialFailed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::TreasureYetiTutorialFailed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnZombieIceAgeChiefSpwanWind(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieIceAgeChiefSpwanWind];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnZombieWarningEffectStarted()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ZombieWarningEffectStarted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCollectableSeedRainFinished(CollectableSeedRain* i_collectableSeedRain)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableSeedRainFinished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectableSeedRain, "CollectableSeedRain");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFestivalGameModeCountChange()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::FestivalGameModeCountChange];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlayFloatingIceCarryingAnim()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlayFloatingIceCarryingAnim];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnStarvingChomperEatDodorider(StarvingChomper* i_starvingChomper)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::StarvingChomperEatDodorider];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_starvingChomper, "StarvingChomper");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSyncProfileFromServerFinish(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SyncProfileFromServerFinish];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnChallengeModuleGameplayEnded()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ChallengeModuleGameplayEnded];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnCloseCurrentGemProductNotice(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CloseCurrentGemProductNotice];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCollectableCollectionStarted(Collectable* i_collectable)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableCollectionStarted];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectable, "Collectable");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnDodoRiderRunOutBorderWorning()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::DodoRiderRunOutBorderWorning];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnBossSetAbsoluteFillPercentage(float i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::BossSetAbsoluteFillPercentage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCollectableCollectionFinished(Collectable* i_collectable)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CollectableCollectionFinished];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_collectable, "Collectable");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnProcessRedPackLeaderBoardInfo(S2C_ICloud_RedPackLeaderBoard const* i_s2C_ICloud_RedPackLeaderBoard)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProcessRedPackLeaderBoardInfo];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_s2C_ICloud_RedPackLeaderBoard, "S2C_ICloud_RedPackLeaderBoard");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnRechargeCheckOnServerComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::RechargeCheckOnServerComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnLevelUpTutorialFinishFirstStep()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::LevelUpTutorialFinishFirstStep];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnToolAppliedPlantfoodToGridItem(GridItem* i_gridItem)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ToolAppliedPlantfoodToGridItem];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItem, "GridItem");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnVaseBreakerEndlessWaveComplete()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::VaseBreakerEndlessWaveComplete];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameCenterAuthenticationChanged(bool i_flag)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameCenterAuthenticationChanged];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushBool(i_flag);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnViewBoardOrZombiesButtonPressed()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::ViewBoardOrZombiesButtonPressed];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnPlantBloverBlowAwayJetpackZombie()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::PlantBloverBlowAwayJetpackZombie];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGridItemPlantConditionTargetKilled(GridItem* i_gridItem)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GridItemPlantConditionTargetKilled];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_gridItem, "GridItem");
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGatherPlantlessPlantingRestrictions(Sexy::Point const& i_point, std::vector<PlantingReason, std::allocator<PlantingReason> >* i_plantingReason)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GatherPlantlessPlantingRestrictions];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushUserType(i_point, "Sexy::Point");
		PushUserType(i_plantingReason, "std::vector<PlantingReason>");
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnProgressMeterSetCurrentDisplayPercentage(unsigned char i_value)
{
	double value = i_value;
	std::vector<int>& handlers = m_handlers[(void*)&Message::ProgressMeterSetCurrentDisplayPercentage];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnFake(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::Fake];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnGift(std::string const& i_name, int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::Gift];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnOpenUI(std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::OpenUI];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnSunAdd(int i_value)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SunAdd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		gLuaEngine->ExecuteByHandler(*it, 1);
	}
}

void LMMessageRouter::OnCoinUse(int i_value, std::string const& i_name)
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::CoinUse];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		PushNumber(i_value);
		PushString(i_name);
		gLuaEngine->ExecuteByHandler(*it, 2);
	}
}

void LMMessageRouter::OnGameEnd()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameEnd];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnGameWon()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::GameWon];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

void LMMessageRouter::OnSNSFlow()
{
	std::vector<int>& handlers = m_handlers[(void*)&Message::SNSFlow];
	for (std::vector<int>::iterator it = handlers.begin(); it != handlers.end(); ++it)
	{
		int top = toluafix_gettop(gLuaEngine->m_luaState);
		StackClean clean(gLuaEngine->m_luaState, top);
		gLuaEngine->ExecuteByHandler(*it, 0);
	}
}

/////////////// Message posters ///////////////

void LMMessageRouter::PostOpenUI(std::string const& i_name)
{
	gMessageRouter->Post(&Message::OpenUI, i_name);
}

void LMMessageRouter::PostSunAdd(int i_value)
{
	gMessageRouter->Post(&Message::SunAdd, i_value);
}

void LMMessageRouter::PostCoinUse(int i_value, std::string const& i_name)
{
	gMessageRouter->Post(&Message::CoinUse, i_value, i_name);
}

void LMMessageRouter::PostGameEnd()
{
	gMessageRouter->Post(&Message::GameEnd);
}

void LMMessageRouter::PostGameWon()
{
	gMessageRouter->Post(&Message::GameWon);
}

void LMMessageRouter::PostSNSFlow()
{
	gMessageRouter->Post(&Message::SNSFlow);
}

void LMMessageRouter::PostBrainDie(GridItemBrain* i_gridItemBrain)
{
	gMessageRouter->Post(&Message::BrainDie, i_gridItemBrain);
}

void LMMessageRouter::PostGameLoad(int i_value)
{
	gMessageRouter->Post(&Message::GameLoad, i_value);
}

void LMMessageRouter::PostGameLost()
{
	gMessageRouter->Post(&Message::GameLost);
}

void LMMessageRouter::PostHugeWave()
{
	gMessageRouter->Post(&Message::HugeWave);
}

void LMMessageRouter::PostMowerDie(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::MowerDie, i_lawnMower);
}

void LMMessageRouter::PostMsgError(int i_value)
{
	gMessageRouter->Post(&Message::MsgError, i_value);
}

void LMMessageRouter::PostSnakeAdd()
{
	gMessageRouter->Post(&Message::SnakeAdd);
}

void LMMessageRouter::PostSunSpent(int i_value)
{
	gMessageRouter->Post(&Message::SunSpent, i_value);
}

void LMMessageRouter::PostWishItem(std::string const& i_name)
{
	gMessageRouter->Post(&Message::WishItem, i_name);
}

void LMMessageRouter::PostBuyItemOK(int i_value)
{
	gMessageRouter->Post(&Message::BuyItemOK, i_value);
}

void LMMessageRouter::PostChargePay(std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::ChargePay, i_name, i_value);
}

void LMMessageRouter::PostDLCRecord(int i_value)
{
	gMessageRouter->Post(&Message::DLCRecord, i_value);
}

void LMMessageRouter::PostFinalWave()
{
	gMessageRouter->Post(&Message::FinalWave);
}

void LMMessageRouter::PostGameBegin()
{
	gMessageRouter->Post(&Message::GameBegin);
}

void LMMessageRouter::PostGameReady()
{
	gMessageRouter->Post(&Message::GameReady);
}

void LMMessageRouter::PostGameStart()
{
	gMessageRouter->Post(&Message::GameStart);
}

void LMMessageRouter::PostGetReward(std::string const& i_name, std::string const& i_name2)
{
	gMessageRouter->Post(&Message::GetReward, i_name, i_name2);
}

void LMMessageRouter::PostNPCDrawed(Sexy::Graphics* i_graphics)
{
	gMessageRouter->Post(&Message::NPCDrawed, i_graphics);
}

void LMMessageRouter::PostPlantDied(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantDied, i_plant);
}

void LMMessageRouter::PostPlantFire()
{
	gMessageRouter->Post(&Message::PlantFire);
}

void LMMessageRouter::PostSunBanked(int i_value)
{
	gMessageRouter->Post(&Message::SunBanked, i_value);
}

void LMMessageRouter::PostWaveEnded(int i_value, WaveType::WaveType i_waveType, bool i_flag)
{
	gMessageRouter->Post(&Message::WaveEnded, i_value, i_waveType, i_flag);
}

void LMMessageRouter::PostClearBoard()
{
	gMessageRouter->Post(&Message::ClearBoard);
}

void LMMessageRouter::PostDecompress(int i_value)
{
	gMessageRouter->Post(&Message::Decompress, i_value);
}

void LMMessageRouter::PostGameCharge(std::string const& i_name, std::string const& i_name2, std::string const& i_name3)
{
	gMessageRouter->Post(&Message::GameCharge, i_name, i_name2, i_name3);
}

void LMMessageRouter::PostGamePaused()
{
	gMessageRouter->Post(&Message::GamePaused);
}

void LMMessageRouter::PostGateUnLock(MapEventItem const* i_mapEventItem, std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::GateUnLock, i_mapEventItem, i_name, i_value);
}

void LMMessageRouter::PostLevelEnded()
{
	gMessageRouter->Post(&Message::LevelEnded);
}

void LMMessageRouter::PostLineUnlock(MapEventItem const* i_mapEventItem, std::string& i_name, int i_value)
{
	gMessageRouter->Post(&Message::LineUnlock, i_mapEventItem, i_name, i_value);
}

void LMMessageRouter::PostMissTarget()
{
	gMessageRouter->Post(&Message::MissTarget);
}

void LMMessageRouter::PostPatchEvent(std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::PatchEvent, i_name, i_value);
}

void LMMessageRouter::PostPlantAdded(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantAdded, i_plant);
}

void LMMessageRouter::PostPlantFrost(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantFrost, i_plant);
}

void LMMessageRouter::PostPlantTouch(Sexy::Point const& i_point)
{
	gMessageRouter->Post(&Message::PlantTouch, i_point);
}

void LMMessageRouter::PostSunBankMax(bool i_flag)
{
	gMessageRouter->Post(&Message::SunBankMax, i_flag);
}

void LMMessageRouter::PostSunChanged(int i_value)
{
	gMessageRouter->Post(&Message::SunChanged, i_value);
}

void LMMessageRouter::PostSunClicked(CollectableSun* i_collectableSun, int i_value)
{
	gMessageRouter->Post(&Message::SunClicked, i_collectableSun, i_value);
}

void LMMessageRouter::PostTmallClick()
{
	gMessageRouter->Post(&Message::TmallClick);
}

void LMMessageRouter::PostVaseBroken(GridItemVase* i_gridItemVase)
{
	gMessageRouter->Post(&Message::VaseBroken, i_gridItemVase);
}

void LMMessageRouter::PostZombieDied(Zombie* i_zombie, DamageInfo const* i_damageInfo)
{
	gMessageRouter->Post(&Message::ZombieDied, i_zombie, i_damageInfo);
}

void LMMessageRouter::PostCoinSpawned(CollectableCoin* i_collectableCoin)
{
	gMessageRouter->Post(&Message::CoinSpawned, i_collectableCoin);
}

void LMMessageRouter::PostCursorAdded(BaseCursor* i_baseCursor)
{
	gMessageRouter->Post(&Message::CursorAdded, i_baseCursor);
}

void LMMessageRouter::PostGetFreeGems(std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::GetFreeGems, i_name, i_value);
}

void LMMessageRouter::PostGoldCanOpen(TreasurePool const* i_treasurePool, std::vector<TreasureReward const*, std::allocator<TreasureReward const*> >& i_treasureReward)
{
	gMessageRouter->Post(&Message::GoldCanOpen, i_treasurePool, i_treasureReward);
}

void LMMessageRouter::PostLilyPadDied(GridItemLilyPad* i_gridItemLilyPad)
{
	gMessageRouter->Post(&Message::LilyPadDied, i_gridItemLilyPad);
}

void LMMessageRouter::PostOakArrowAdd()
{
	gMessageRouter->Post(&Message::OakArrowAdd);
}

void LMMessageRouter::PostPlantDiedBy(Plant* i_plant, bool i_flag)
{
	gMessageRouter->Post(&Message::PlantDiedBy, i_plant, i_flag);
}

void LMMessageRouter::PostReviveClose()
{
	gMessageRouter->Post(&Message::ReviveClose);
}

void LMMessageRouter::PostTideChanged(TideModule const* i_tideModule)
{
	gMessageRouter->Post(&Message::TideChanged, i_tideModule);
}

void LMMessageRouter::PostWaveStarted(int i_value, WaveType::WaveType i_waveType, bool i_flag)
{
	gMessageRouter->Post(&Message::WaveStarted, i_value, i_waveType, i_flag);
}

void LMMessageRouter::PostWavesNotify(int i_value)
{
	gMessageRouter->Post(&Message::WavesNotify, i_value);
}

void LMMessageRouter::PostZombieBlown(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieBlown, i_zombie);
}

void LMMessageRouter::PostZombieMowed(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::ZombieMowed, i_lawnMower);
}

void LMMessageRouter::PostAppLostFocus()
{
	gMessageRouter->Post(&Message::AppLostFocus);
}

void LMMessageRouter::PostBombUnlocked()
{
	gMessageRouter->Post(&Message::BombUnlocked);
}

void LMMessageRouter::PostBossPowerWin(bool i_flag)
{
	gMessageRouter->Post(&Message::BossPowerWin, i_flag);
}

void LMMessageRouter::PostGameUnpaused()
{
	gMessageRouter->Post(&Message::GameUnpaused);
}

void LMMessageRouter::PostItemExChange(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::ItemExChange, i_magentoProductProps, i_value, i_value2);
}

void LMMessageRouter::PostItemPurchase(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	gMessageRouter->Post(&Message::ItemPurchase, i_magentoProductProps, i_value);
}

void LMMessageRouter::PostMissionStart(std::string const& i_name, std::string const& i_name2, int i_value)
{
	gMessageRouter->Post(&Message::MissionStart, i_name, i_name2, i_value);
}

void LMMessageRouter::PostMowerCreated(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::MowerCreated, i_lawnMower);
}

void LMMessageRouter::PostNoticeMainUI(AccessoryContent* i_accessoryContent)
{
	gMessageRouter->Post(&Message::NoticeMainUI, i_accessoryContent);
}

void LMMessageRouter::PostOakHeadShoot(Sexy::SexyVector3 const& i_sexyVector3)
{
	gMessageRouter->Post(&Message::OakHeadShoot, i_sexyVector3);
}

void LMMessageRouter::PostPlantDestory(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantDestory, i_plant);
}

void LMMessageRouter::PostPlantFoodEnd(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantFoodEnd, i_plant);
}

void LMMessageRouter::PostPlantLevelUp(std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::PlantLevelUp, i_name, i_value);
}

void LMMessageRouter::PostPlantPlanted(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantPlanted, i_plant);
}

void LMMessageRouter::PostPlayerLogout()
{
	gMessageRouter->Post(&Message::PlayerLogout);
}

void LMMessageRouter::PostToturiIgnore(int i_value)
{
	gMessageRouter->Post(&Message::ToturiIgnore, i_value);
}

void LMMessageRouter::PostZombieTossed(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieTossed, i_zombie);
}

void LMMessageRouter::PostBombTriggered(Bomb* i_bomb)
{
	gMessageRouter->Post(&Message::BombTriggered, i_bomb);
}

void LMMessageRouter::PostBuyItemCancel(int i_value)
{
	gMessageRouter->Post(&Message::BuyItemCancel, i_value);
}

void LMMessageRouter::PostCardPlayClose()
{
	gMessageRouter->Post(&Message::CardPlayClose);
}

void LMMessageRouter::PostColMissWalrus(int i_value)
{
	gMessageRouter->Post(&Message::ColMissWalrus, i_value);
}

void LMMessageRouter::PostDodoRiderDied()
{
	gMessageRouter->Post(&Message::DodoRiderDied);
}

void LMMessageRouter::PostEliminateOnce()
{
	gMessageRouter->Post(&Message::EliminateOnce);
}

void LMMessageRouter::PostEventPurchase(EventMetrics* i_eventMetrics, int i_value)
{
	gMessageRouter->Post(&Message::EventPurchase, i_eventMetrics, i_value);
}

void LMMessageRouter::PostGameplayEnded()
{
	gMessageRouter->Post(&Message::GameplayEnded);
}

void LMMessageRouter::PostHurrikaleWind(int i_value)
{
	gMessageRouter->Post(&Message::HurrikaleWind, i_value);
}

void LMMessageRouter::PostLevelStarting()
{
	gMessageRouter->Post(&Message::LevelStarting);
}

void LMMessageRouter::PostMissionFinish()
{
	gMessageRouter->Post(&Message::MissionFinish);
}

void LMMessageRouter::PostMissionGemUse(std::string const& i_name, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::MissionGemUse, i_name, i_value, i_value2);
}

void LMMessageRouter::PostMissionUnlock(std::string const& i_name)
{
	gMessageRouter->Post(&Message::MissionUnlock, i_name);
}

void LMMessageRouter::PostMowerLaunched(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::MowerLaunched, i_lawnMower);
}

void LMMessageRouter::PostOakArrowTouch(int i_value)
{
	gMessageRouter->Post(&Message::OakArrowTouch, i_value);
}

void LMMessageRouter::PostOakShootTouch(Sexy::Point const& i_point)
{
	gMessageRouter->Post(&Message::OakShootTouch, i_point);
}

void LMMessageRouter::PostPlantAbsorbed(Sexy::Point const& i_point, float i_value)
{
	gMessageRouter->Post(&Message::PlantAbsorbed, i_point, i_value);
}

void LMMessageRouter::PostPlantAttacked(Plant* i_plant, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::PlantAttacked, i_plant, i_value, i_value2);
}

void LMMessageRouter::PostPlantIcecubed(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantIcecubed, i_plant);
}

void LMMessageRouter::PostPlantShoveled(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantShoveled, i_plant);
}

void LMMessageRouter::PostPlantTrialBuy(int i_value, std::string const& i_name)
{
	gMessageRouter->Post(&Message::PlantTrialBuy, i_value, i_name);
}

void LMMessageRouter::PostPlantUnlocked(std::string const& i_name)
{
	gMessageRouter->Post(&Message::PlantUnlocked, i_name);
}

void LMMessageRouter::PostPlantUpgraded(Plant* i_plant, int i_value)
{
	gMessageRouter->Post(&Message::PlantUpgraded, i_plant, i_value);
}

void LMMessageRouter::PostPlantfoodUsed(std::string const& i_name)
{
	gMessageRouter->Post(&Message::PlantfoodUsed, i_name);
}

void LMMessageRouter::PostPuddleSpawned(BoardEntity* i_boardEntity)
{
	gMessageRouter->Post(&Message::PuddleSpawned, i_boardEntity);
}

void LMMessageRouter::PostRailcartMoved(GridItemRailcart* i_gridItemRailcart)
{
	gMessageRouter->Post(&Message::RailcartMoved, i_gridItemRailcart);
}

void LMMessageRouter::PostReviveSucceed()
{
	gMessageRouter->Post(&Message::ReviveSucceed);
}

void LMMessageRouter::PostRowMissWalrus(int i_value)
{
	gMessageRouter->Post(&Message::RowMissWalrus, i_value);
}

void LMMessageRouter::PostSnakeHitBlock()
{
	gMessageRouter->Post(&Message::SnakeHitBlock);
}

void LMMessageRouter::PostSnakeSlowDown()
{
	gMessageRouter->Post(&Message::SnakeSlowDown);
}

void LMMessageRouter::PostStarCompleted(std::string const& i_name)
{
	gMessageRouter->Post(&Message::StarCompleted, i_name);
}

void LMMessageRouter::PostZombieFlicked(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieFlicked, i_zombie);
}

void LMMessageRouter::PostZombieInOcean(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieInOcean, i_zombie);
}

void LMMessageRouter::PostZombiePinched(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombiePinched, i_zombie);
}

void LMMessageRouter::PostZombiePlanted(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombiePlanted, i_zombie);
}

void LMMessageRouter::PostActionComplete()
{
	gMessageRouter->Post(&Message::ActionComplete);
}

void LMMessageRouter::PostAppResumeFocus()
{
	gMessageRouter->Post(&Message::AppResumeFocus);
}

void LMMessageRouter::PostBananaLaunched()
{
	gMessageRouter->Post(&Message::BananaLaunched);
}

void LMMessageRouter::PostBananaSelected()
{
	gMessageRouter->Post(&Message::BananaSelected);
}

void LMMessageRouter::PostBuyTimeMetrics(std::vector<LogCacheInfo, std::allocator<LogCacheInfo> >& i_logCacheInfo)
{
	gMessageRouter->Post(&Message::BuyTimeMetrics, i_logCacheInfo);
}

void LMMessageRouter::PostDodoRiderDying()
{
	gMessageRouter->Post(&Message::DodoRiderDying);
}

void LMMessageRouter::PostFireGourdIsHit(PlantFireGourd* i_plantFireGourd)
{
	gMessageRouter->Post(&Message::FireGourdIsHit, i_plantFireGourd);
}

void LMMessageRouter::PostGemCurrencyAdd(int i_value)
{
	gMessageRouter->Post(&Message::GemCurrencyAdd, i_value);
}

void LMMessageRouter::PostGemFakeSpawned(CollectableGemFake* i_collectableGemFake)
{
	gMessageRouter->Post(&Message::GemFakeSpawned, i_collectableGemFake);
}

void LMMessageRouter::PostGetGachaReward(int i_value)
{
	gMessageRouter->Post(&Message::GetGachaReward, i_value);
}

void LMMessageRouter::PostHolonutWillDie()
{
	gMessageRouter->Post(&Message::HolonutWillDie);
}

void LMMessageRouter::PostHugeWaveComing(bool i_flag, int i_value)
{
	gMessageRouter->Post(&Message::HugeWaveComing, i_flag, i_value);
}

void LMMessageRouter::PostMainMenuLoaded()
{
	gMessageRouter->Post(&Message::MainMenuLoaded);
}

void LMMessageRouter::PostMissileDropped(CarrotMissile* i_carrotMissile)
{
	gMessageRouter->Post(&Message::MissileDropped, i_carrotMissile);
}

void LMMessageRouter::PostMissionGemsUse(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, bool i_flag, int i_value)
{
	gMessageRouter->Post(&Message::MissionGemsUse, i_magentoProductProps, i_flag, i_value);
}

void LMMessageRouter::PostMowerTriggered(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::MowerTriggered, i_lawnMower);
}

void LMMessageRouter::PostOakArrowHitted(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::OakArrowHitted, i_value, i_value2);
}

void LMMessageRouter::PostPlantFoodStart()
{
	gMessageRouter->Post(&Message::PlantFoodStart);
}

void LMMessageRouter::PostPlayerStarFlow(int i_value)
{
	gMessageRouter->Post(&Message::PlayerStarFlow, i_value);
}

void LMMessageRouter::PostPowerupWarning(BasePowerup* i_basePowerup)
{
	gMessageRouter->Post(&Message::PowerupWarning, i_basePowerup);
}

void LMMessageRouter::PostProfileCreated(Sexy::RtWeakPtr<PlayerInfo> const& i_playerInfo)
{
	gMessageRouter->Post(&Message::ProfileCreated, i_playerInfo);
}

void LMMessageRouter::PostSpawnDodoRider(bool i_flag)
{
	gMessageRouter->Post(&Message::SpawnDodoRider, i_flag);
}

void LMMessageRouter::PostTutorialFinish()
{
	gMessageRouter->Post(&Message::TutorialFinish);
}

void LMMessageRouter::PostZombieDropHead(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieDropHead, i_zombie);
}

void LMMessageRouter::PostZombieDropLoot(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieDropLoot, i_zombie);
}

void LMMessageRouter::PostAvatarPiecesAdd(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	gMessageRouter->Post(&Message::AvatarPiecesAdd, i_magentoProductProps, i_value);
}

void LMMessageRouter::PostBindAskForMerge(Sexy::StructuredData const* i_structuredData)
{
	gMessageRouter->Post(&Message::BindAskForMerge, i_structuredData);
}

void LMMessageRouter::PostBossChangePhase()
{
	gMessageRouter->Post(&Message::BossChangePhase);
}

void LMMessageRouter::PostBossFlashDamage()
{
	gMessageRouter->Post(&Message::BossFlashDamage);
}

void LMMessageRouter::PostBuyNewerPresent()
{
	gMessageRouter->Post(&Message::BuyNewerPresent);
}

void LMMessageRouter::PostChallengeFailed(Challenge* i_challenge)
{
	gMessageRouter->Post(&Message::ChallengeFailed, i_challenge);
}

void LMMessageRouter::PostCoinFakeSpawned(CollectableCoinFake* i_collectableCoinFake)
{
	gMessageRouter->Post(&Message::CoinFakeSpawned, i_collectableCoinFake);
}

void LMMessageRouter::PostConveyorAddSeed(ConveyorAddSeedInstruction const& i_conveyorAddSeedInstruction)
{
	gMessageRouter->Post(&Message::ConveyorAddSeed, i_conveyorAddSeedInstruction);
}

void LMMessageRouter::PostCursorDestroyed(BaseCursor* i_baseCursor)
{
	gMessageRouter->Post(&Message::CursorDestroyed, i_baseCursor);
}

void LMMessageRouter::PostDangerRoomReady()
{
	gMessageRouter->Post(&Message::DangerRoomReady);
}

void LMMessageRouter::PostDodoriderKilled(bool i_flag)
{
	gMessageRouter->Post(&Message::DodoriderKilled, i_flag);
}

void LMMessageRouter::PostDownloaderError()
{
	gMessageRouter->Post(&Message::DownloaderError);
}

void LMMessageRouter::PostEnableGridItems()
{
	gMessageRouter->Post(&Message::EnableGridItems);
}

void LMMessageRouter::PostForceReloadData()
{
	gMessageRouter->Post(&Message::ForceReloadData);
}

void LMMessageRouter::PostGemCompensation(int i_value)
{
	gMessageRouter->Post(&Message::GemCompensation, i_value);
}

void LMMessageRouter::PostGetRechargeGems(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::GetRechargeGems, i_value, i_value2);
}

void LMMessageRouter::PostGetUpdateReward()
{
	gMessageRouter->Post(&Message::GetUpdateReward);
}

void LMMessageRouter::PostNewWaveStarting(int i_value, WaveDefinition const* i_waveDefinition)
{
	gMessageRouter->Post(&Message::NewWaveStarting, i_value, i_waveDefinition);
}

void LMMessageRouter::PostPlantPackageBuy(PlantPackage* i_plantPackage)
{
	gMessageRouter->Post(&Message::PlantPackageBuy, i_plantPackage);
}

void LMMessageRouter::PostPowerupEquipped(std::string const& i_name)
{
	gMessageRouter->Post(&Message::PowerupEquipped, i_name);
}

void LMMessageRouter::PostPowerupSelected(BasePowerup* i_basePowerup)
{
	gMessageRouter->Post(&Message::PowerupSelected, i_basePowerup);
}

void LMMessageRouter::PostProfileSelected()
{
	gMessageRouter->Post(&Message::ProfileSelected);
}

void LMMessageRouter::PostRefreshCardData()
{
	gMessageRouter->Post(&Message::RefreshCardData);
}

void LMMessageRouter::PostStreetLampSheep(Plant* i_plant)
{
	gMessageRouter->Post(&Message::StreetLampSheep, i_plant);
}

void LMMessageRouter::PostTakePlantWeapon(std::string const& i_name)
{
	gMessageRouter->Post(&Message::TakePlantWeapon, i_name);
}

void LMMessageRouter::PostUpdateAccountId(Sexy::StructuredData const* i_structuredData)
{
	gMessageRouter->Post(&Message::UpdateAccountId, i_structuredData);
}

void LMMessageRouter::PostZombieDestroyed(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieDestroyed, i_zombie);
}

void LMMessageRouter::PosttakeSpawnShield()
{
	gMessageRouter->Post(&Message::takeSpawnShield);
}

void LMMessageRouter::PostAccountIdChanged()
{
	gMessageRouter->Post(&Message::AccountIdChanged);
}

void LMMessageRouter::PostCheckUpdateClick()
{
	gMessageRouter->Post(&Message::CheckUpdateClick);
}

void LMMessageRouter::PostDangerRoomFinish(std::vector<PlantInfo, std::allocator<PlantInfo> >& i_plantInfo, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::DangerRoomFinish, i_plantInfo, i_value, i_value2);
}

void LMMessageRouter::PostDodoRiderLanding()
{
	gMessageRouter->Post(&Message::DodoRiderLanding);
}

void LMMessageRouter::PostEliminateBlocked(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::EliminateBlocked, i_value, i_value2);
}

void LMMessageRouter::PostExchangeComplete(bool i_flag)
{
	gMessageRouter->Post(&Message::ExchangeComplete, i_flag);
}

void LMMessageRouter::PostItemCoinPurchase(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps)
{
	gMessageRouter->Post(&Message::ItemCoinPurchase, i_magentoProductProps);
}

void LMMessageRouter::PostKillChooseDialog(UIWidget* i_uIWidget)
{
	gMessageRouter->Post(&Message::KillChooseDialog, i_uIWidget);
}

void LMMessageRouter::PostLuaNotifyGeneral(std::string const& i_name)
{
	gMessageRouter->Post(&Message::LuaNotifyGeneral, i_name);
}

void LMMessageRouter::PostMowerInitialized(LawnMower* i_lawnMower)
{
	gMessageRouter->Post(&Message::MowerInitialized, i_lawnMower);
}

void LMMessageRouter::PostPlantCostChanged(Plant* i_plant, int i_value)
{
	gMessageRouter->Post(&Message::PlantCostChanged, i_plant, i_value);
}

void LMMessageRouter::PostPlantDamageTaken(Plant* i_plant, DamageInfo& i_damageInfo)
{
	gMessageRouter->Post(&Message::PlantDamageTaken, i_plant, i_damageInfo);
}

void LMMessageRouter::PostPlantPlantfooded(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantPlantfooded, i_plant);
}

void LMMessageRouter::PostPlantfoodGrabbed(CollectablePlantfood* i_collectablePlantfood)
{
	gMessageRouter->Post(&Message::PlantfoodGrabbed, i_collectablePlantfood);
}

void LMMessageRouter::PostPlantfoodSpawned(CollectablePlantfood* i_collectablePlantfood)
{
	gMessageRouter->Post(&Message::PlantfoodSpawned, i_collectablePlantfood);
}

void LMMessageRouter::PostPowerupActivated(BasePowerup* i_basePowerup, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::PowerupActivated, i_basePowerup, i_value, i_value2);
}

void LMMessageRouter::PostRedPackPurchased(int i_value)
{
	gMessageRouter->Post(&Message::RedPackPurchased, i_value);
}

void LMMessageRouter::PostSandstormSpawned(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::SandstormSpawned, i_zombie);
}

void LMMessageRouter::PostSnakeHeadHitBody()
{
	gMessageRouter->Post(&Message::SnakeHeadHitBody);
}

void LMMessageRouter::PostSpawnRiverEntity(RiverEntity* i_riverEntity)
{
	gMessageRouter->Post(&Message::SpawnRiverEntity, i_riverEntity);
}

void LMMessageRouter::PostStartGameOffLine()
{
	gMessageRouter->Post(&Message::StartGameOffLine);
}

void LMMessageRouter::PosttakeFreezingWind()
{
	gMessageRouter->Post(&Message::takeFreezingWind);
}

void LMMessageRouter::PostBossSetPhaseCount(int i_value)
{
	gMessageRouter->Post(&Message::BossSetPhaseCount, i_value);
}

void LMMessageRouter::PostBuyItemPaySuccess()
{
	gMessageRouter->Post(&Message::BuyItemPaySuccess);
}

void LMMessageRouter::PostCardPlayBuyFinish()
{
	gMessageRouter->Post(&Message::CardPlayBuyFinish);
}

void LMMessageRouter::PostCartInstanceEvent(MagentoProductProps* i_magentoProductProps)
{
	gMessageRouter->Post(&Message::CartInstanceEvent, i_magentoProductProps);
}

void LMMessageRouter::PostFlagWaveTriggered(int i_value)
{
	gMessageRouter->Post(&Message::FlagWaveTriggered, i_value);
}

void LMMessageRouter::PostGemCurrencyBanked(int i_value)
{
	gMessageRouter->Post(&Message::GemCurrencyBanked, i_value);
}

void LMMessageRouter::PostGravestoneCreated(GridItemGravestone* i_gridItemGravestone)
{
	gMessageRouter->Post(&Message::GravestoneCreated, i_gridItemGravestone);
}

void LMMessageRouter::PostLevelLoadComplete()
{
	gMessageRouter->Post(&Message::LevelLoadComplete);
}

void LMMessageRouter::PostNPCSpawnFakeCoins()
{
	gMessageRouter->Post(&Message::NPCSpawnFakeCoins);
}

void LMMessageRouter::PostNotifyWhenChanged(PlantFramework* i_plantFramework, int i_value)
{
	gMessageRouter->Post(&Message::NotifyWhenChanged, i_plantFramework, i_value);
}

void LMMessageRouter::PostPlantUnLockByStar(int i_value, std::string const& i_name)
{
	gMessageRouter->Post(&Message::PlantUnLockByStar, i_value, i_name);
}

void LMMessageRouter::PostPlantUpgradeTouch(Sexy::Point const& i_point)
{
	gMessageRouter->Post(&Message::PlantUpgradeTouch, i_point);
}

void LMMessageRouter::PostPowerupDeselected(BasePowerup* i_basePowerup)
{
	gMessageRouter->Post(&Message::PowerupDeselected, i_basePowerup);
}

void LMMessageRouter::PostReadyForLawnItems()
{
	gMessageRouter->Post(&Message::ReadyForLawnItems);
}

void LMMessageRouter::PostSeedPacketPlanted(SeedPacket* i_seedPacket)
{
	gMessageRouter->Post(&Message::SeedPacketPlanted, i_seedPacket);
}

void LMMessageRouter::PostSnakeRunOutBorder()
{
	gMessageRouter->Post(&Message::SnakeRunOutBorder);
}

void LMMessageRouter::PostSunIsInsufficient()
{
	gMessageRouter->Post(&Message::SunIsInsufficient);
}

void LMMessageRouter::PostSunSpawnedFromSky(CollectableSun* i_collectableSun)
{
	gMessageRouter->Post(&Message::SunSpawnedFromSky, i_collectableSun);
}

void LMMessageRouter::PostToggleOverrideSet(std::string const& i_name, bool i_flag)
{
	gMessageRouter->Post(&Message::ToggleOverrideSet, i_name, i_flag);
}

void LMMessageRouter::PostUniverseMapOpened()
{
	gMessageRouter->Post(&Message::UniverseMapOpened);
}

void LMMessageRouter::PostZombieDamageTaken(Zombie* i_zombie, DamageInfo const& i_damageInfo)
{
	gMessageRouter->Post(&Message::ZombieDamageTaken, i_zombie, i_damageInfo);
}

void LMMessageRouter::PostBoardRegionResized(BoardRegion* i_boardRegion)
{
	gMessageRouter->Post(&Message::BoardRegionResized, i_boardRegion);
}

void LMMessageRouter::PostChooseUpdateResult(int i_value)
{
	gMessageRouter->Post(&Message::ChooseUpdateResult, i_value);
}

void LMMessageRouter::PostCollectableExpired(Collectable* i_collectable)
{
	gMessageRouter->Post(&Message::CollectableExpired, i_collectable);
}

void LMMessageRouter::PostConveyorRemoveSeed(ConveyorRemoveSeedInstruction const& i_conveyorRemoveSeedInstruction)
{
	gMessageRouter->Post(&Message::ConveyorRemoveSeed, i_conveyorRemoveSeedInstruction);
}

void LMMessageRouter::PostDangerRoomAwardGet(int i_value)
{
	gMessageRouter->Post(&Message::DangerRoomAwardGet, i_value);
}

void LMMessageRouter::PostDisplayLevelSelect(int i_value)
{
	gMessageRouter->Post(&Message::DisplayLevelSelect, i_value);
}

void LMMessageRouter::PostGargantuarDefeated(ZombieGargantuar* i_zombieGargantuar)
{
	gMessageRouter->Post(&Message::GargantuarDefeated, i_zombieGargantuar);
}

void LMMessageRouter::PostGemCurrencyChanged(int i_value)
{
	gMessageRouter->Post(&Message::GemCurrencyChanged, i_value);
}

void LMMessageRouter::PostKeyCurrencyChanged()
{
	gMessageRouter->Post(&Message::KeyCurrencyChanged);
}

void LMMessageRouter::PostLevelRewardDropped()
{
	gMessageRouter->Post(&Message::LevelRewardDropped);
}

void LMMessageRouter::PostNPCFinishedExiting(CrazyNPC* i_crazyNPC)
{
	gMessageRouter->Post(&Message::NPCFinishedExiting, i_crazyNPC);
}

void LMMessageRouter::PostOakArrowAutoReload()
{
	gMessageRouter->Post(&Message::OakArrowAutoReload);
}

void LMMessageRouter::PostPauseButtonPressed()
{
	gMessageRouter->Post(&Message::PauseButtonPressed);
}

void LMMessageRouter::PostPlantfoodPurchased(std::string const& i_name, int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::PlantfoodPurchased, i_name, i_value, i_value2);
}

void LMMessageRouter::PostPopAllButtonsState()
{
	gMessageRouter->Post(&Message::PopAllButtonsState);
}

void LMMessageRouter::PostPowerupDeactivated(BasePowerup* i_basePowerup)
{
	gMessageRouter->Post(&Message::PowerupDeactivated, i_basePowerup);
}

void LMMessageRouter::PostProfileListChanged()
{
	gMessageRouter->Post(&Message::ProfileListChanged);
}

void LMMessageRouter::PostReadyForFuseLitEnd()
{
	gMessageRouter->Post(&Message::ReadyForFuseLitEnd);
}

void LMMessageRouter::PostReflashStoreGiftUI()
{
	gMessageRouter->Post(&Message::ReflashStoreGiftUI);
}

void LMMessageRouter::PostRefreshCurrentList()
{
	gMessageRouter->Post(&Message::RefreshCurrentList);
}

void LMMessageRouter::PostSandstormDestroyed(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::SandstormDestroyed, i_zombie);
}

void LMMessageRouter::PostServerTimeReceived()
{
	gMessageRouter->Post(&Message::ServerTimeReceived);
}

void LMMessageRouter::PostSetNextWaveVisible(bool i_flag)
{
	gMessageRouter->Post(&Message::SetNextWaveVisible, i_flag);
}

void LMMessageRouter::PostStartButtonPressed()
{
	gMessageRouter->Post(&Message::StartButtonPressed);
}

void LMMessageRouter::PostStartPersistorLoad()
{
	gMessageRouter->Post(&Message::StartPersistorLoad);
}

void LMMessageRouter::PostSunProducedByPlant(CollectableSun* i_collectableSun)
{
	gMessageRouter->Post(&Message::SunProducedByPlant, i_collectableSun);
}

void LMMessageRouter::PostZombieAddedToBoard(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieAddedToBoard, i_zombie);
}

void LMMessageRouter::PostZombieCloseToHouse(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieCloseToHouse, i_zombie);
}

void LMMessageRouter::PostBossSetCurrentPhase(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::BossSetCurrentPhase, i_value, i_value2);
}

void LMMessageRouter::PostCoinCurrencyChanged(int i_value)
{
	gMessageRouter->Post(&Message::CoinCurrencyChanged, i_value);
}

void LMMessageRouter::PostCoinCurrencySpawned(CollectableCoin* i_collectableCoin)
{
	gMessageRouter->Post(&Message::CoinCurrencySpawned, i_collectableCoin);
}

void LMMessageRouter::PostConveyorPickingSeed()
{
	gMessageRouter->Post(&Message::ConveyorPickingSeed);
}

void LMMessageRouter::PostDangerRoomWaveStart(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::DangerRoomWaveStart, i_value, i_value2);
}

void LMMessageRouter::PostDisplaySelectButton(int i_value)
{
	gMessageRouter->Post(&Message::DisplaySelectButton, i_value);
}

void LMMessageRouter::PostDownloaderCompleted(std::string const& i_name)
{
	gMessageRouter->Post(&Message::DownloaderCompleted, i_name);
}

void LMMessageRouter::PostGravestoneDestroyed(GridItemGravestone* i_gridItemGravestone)
{
	gMessageRouter->Post(&Message::GravestoneDestroyed, i_gridItemGravestone);
}

void LMMessageRouter::PostLeafCurrencyChanged(int i_value)
{
	gMessageRouter->Post(&Message::LeafCurrencyChanged, i_value);
}

void LMMessageRouter::PostNPCFinishedEntering(CrazyNPC* i_crazyNPC)
{
	gMessageRouter->Post(&Message::NPCFinishedEntering, i_crazyNPC);
}

void LMMessageRouter::PostNoticeZombieWarning(int i_value, int i_value2, std::string const& i_name)
{
	gMessageRouter->Post(&Message::NoticeZombieWarning, i_value, i_value2, i_name);
}

void LMMessageRouter::PostPlantSmashedToDeath(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantSmashedToDeath, i_plant);
}

void LMMessageRouter::PostPlantUnlockFragment(Sexy::RtWeakPtr<MagentoProductProps> const& i_magentoProductProps, int i_value)
{
	gMessageRouter->Post(&Message::PlantUnlockFragment, i_magentoProductProps, i_value);
}

void LMMessageRouter::PostPlantUpgradeSpawned(CollectablePlantUpgrade* i_collectablePlantUpgrade)
{
	gMessageRouter->Post(&Message::PlantUpgradeSpawned, i_collectablePlantUpgrade);
}

void LMMessageRouter::PostStarCurrencyChanged(int i_value)
{
	gMessageRouter->Post(&Message::StarCurrencyChanged, i_value);
}

void LMMessageRouter::PostStartNewVersionGame()
{
	gMessageRouter->Post(&Message::StartNewVersionGame);
}

void LMMessageRouter::PostStreetLampApplyFood()
{
	gMessageRouter->Post(&Message::StreetLampApplyFood);
}

void LMMessageRouter::PostSunProducedByShovel(int i_value)
{
	gMessageRouter->Post(&Message::SunProducedByShovel, i_value);
}

void LMMessageRouter::PostTreasureYetiRemoved()
{
	gMessageRouter->Post(&Message::TreasureYetiRemoved);
}

void LMMessageRouter::PostTreasureYetiSpawned()
{
	gMessageRouter->Post(&Message::TreasureYetiSpawned);
}

void LMMessageRouter::PostTutorialFunnelEvent(unsigned long i_value)
{
	gMessageRouter->Post(&Message::TutorialFunnelEvent, i_value);
}

void LMMessageRouter::PostWorldMapWorldLoaded()
{
	gMessageRouter->Post(&Message::WorldMapWorldLoaded);
}

void LMMessageRouter::PostAppEnteredBackground()
{
	gMessageRouter->Post(&Message::AppEnteredBackground);
}

void LMMessageRouter::PostBeachWaveChangeColor(bool i_flag)
{
	gMessageRouter->Post(&Message::BeachWaveChangeColor, i_flag);
}

void LMMessageRouter::PostCheckInvisibleZombie(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::CheckInvisibleZombie, i_zombie);
}

void LMMessageRouter::PostCheckMapChooseDialog()
{
	gMessageRouter->Post(&Message::CheckMapChooseDialog);
}

void LMMessageRouter::PostDangerRoomLevelEnded(DangerRoomInfo const& i_dangerRoomInfo)
{
	gMessageRouter->Post(&Message::DangerRoomLevelEnded, i_dangerRoomInfo);
}

void LMMessageRouter::PostDangerRoomWaveFinish(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::DangerRoomWaveFinish, i_value, i_value2);
}

void LMMessageRouter::PostFetchVersionComplete()
{
	gMessageRouter->Post(&Message::FetchVersionComplete);
}

void LMMessageRouter::PostGetCoinsFromPlantBag()
{
	gMessageRouter->Post(&Message::GetCoinsFromPlantBag);
}

void LMMessageRouter::PostInstallUpdateVersion(int i_value)
{
	gMessageRouter->Post(&Message::InstallUpdateVersion, i_value);
}

void LMMessageRouter::PostOakArrowManualReload()
{
	gMessageRouter->Post(&Message::OakArrowManualReload);
}

void LMMessageRouter::PostPurchaseDialogClosed()
{
	gMessageRouter->Post(&Message::PurchaseDialogClosed);
}

void LMMessageRouter::PostShowNextRechargeNode()
{
	gMessageRouter->Post(&Message::ShowNextRechargeNode);
}

void LMMessageRouter::PostToolAppliedPlantfood(PlantGroup* i_plantGroup)
{
	gMessageRouter->Post(&Message::ToolAppliedPlantfood, i_plantGroup);
}

void LMMessageRouter::PostTreasureYetiDefeated()
{
	gMessageRouter->Post(&Message::TreasureYetiDefeated);
}

void LMMessageRouter::PostWorldMapLoadComplete()
{
	gMessageRouter->Post(&Message::WorldMapLoadComplete);
}

void LMMessageRouter::PostZombieRiseFromGround(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ZombieRiseFromGround, i_zombie);
}

void LMMessageRouter::PostAccessorySaleComplete()
{
	gMessageRouter->Post(&Message::AccessorySaleComplete);
}

void LMMessageRouter::PostBossShowProgressMeter()
{
	gMessageRouter->Post(&Message::BossShowProgressMeter);
}

void LMMessageRouter::PostDodoRiderDiedForIntro()
{
	gMessageRouter->Post(&Message::DodoRiderDiedForIntro);
}

void LMMessageRouter::PostDownloadUpdateVersion(int i_value)
{
	gMessageRouter->Post(&Message::DownloadUpdateVersion, i_value);
}

void LMMessageRouter::PostGachaTutorialFinished()
{
	gMessageRouter->Post(&Message::GachaTutorialFinished);
}

void LMMessageRouter::PostGemCurrencyFakeBanked(int i_value)
{
	gMessageRouter->Post(&Message::GemCurrencyFakeBanked, i_value);
}

void LMMessageRouter::PostIntroNarrativeStarted()
{
	gMessageRouter->Post(&Message::IntroNarrativeStarted);
}

void LMMessageRouter::PostNextWaveButtonPressed()
{
	gMessageRouter->Post(&Message::NextWaveButtonPressed);
}

void LMMessageRouter::PostOutroNarrativeStarted()
{
	gMessageRouter->Post(&Message::OutroNarrativeStarted);
}

void LMMessageRouter::PostPersistorLoadComplete()
{
	gMessageRouter->Post(&Message::PersistorLoadComplete);
}

void LMMessageRouter::PostPlantfoodButtonPrimed()
{
	gMessageRouter->Post(&Message::PlantfoodButtonPrimed);
}

void LMMessageRouter::PostPlantfoodCountChanged(int i_value)
{
	gMessageRouter->Post(&Message::PlantfoodCountChanged, i_value);
}

void LMMessageRouter::PostRefreshAvatarCardData()
{
	gMessageRouter->Post(&Message::RefreshAvatarCardData);
}

void LMMessageRouter::PostRefreshStorePlantGift()
{
	gMessageRouter->Post(&Message::RefreshStorePlantGift);
}

void LMMessageRouter::PostSeedPacketTypeChanged(SeedPacket* i_seedPacket)
{
	gMessageRouter->Post(&Message::SeedPacketTypeChanged, i_seedPacket);
}

void LMMessageRouter::PostSnakeHandleTouchState(int i_value)
{
	gMessageRouter->Post(&Message::SnakeHandleTouchState, i_value);
}

void LMMessageRouter::PostzombossMechTakeDamage(std::string const& i_name)
{
	gMessageRouter->Post(&Message::zombossMechTakeDamage, i_name);
}

void LMMessageRouter::PostBananaTappedOnCooldown()
{
	gMessageRouter->Post(&Message::BananaTappedOnCooldown);
}

void LMMessageRouter::PostBossSetPhasePercentage(float i_value)
{
	gMessageRouter->Post(&Message::BossSetPhasePercentage, i_value);
}

void LMMessageRouter::PostCheckValidChooseDialog()
{
	gMessageRouter->Post(&Message::CheckValidChooseDialog);
}

void LMMessageRouter::PostCoinCurrencyFakeBanked(int i_value)
{
	gMessageRouter->Post(&Message::CoinCurrencyFakeBanked, i_value);
}

void LMMessageRouter::PostDodoriderJumpIntoRiver()
{
	gMessageRouter->Post(&Message::DodoriderJumpIntoRiver);
}

void LMMessageRouter::PostDownloaderCompletedAll()
{
	gMessageRouter->Post(&Message::DownloaderCompletedAll);
}

void LMMessageRouter::PostGameObjectSerializedIn(GameObject* i_gameObject)
{
	gMessageRouter->Post(&Message::GameObjectSerializedIn, i_gameObject);
}

void LMMessageRouter::PostGemsPurchasedFromStore(int i_value)
{
	gMessageRouter->Post(&Message::GemsPurchasedFromStore, i_value);
}

void LMMessageRouter::PostItemPurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	gMessageRouter->Post(&Message::ItemPurchasedFromStore, i_magentoProductProps);
}

void LMMessageRouter::PostNoticeAccessoryUIClose()
{
	gMessageRouter->Post(&Message::NoticeAccessoryUIClose);
}

void LMMessageRouter::PostPuffshroomGotPlantfood(Sexy::Point const& i_point)
{
	gMessageRouter->Post(&Message::PuffshroomGotPlantfood, i_point);
}

void LMMessageRouter::PostRiverEntityCloseToEdge(RiverEntity* i_riverEntity)
{
	gMessageRouter->Post(&Message::RiverEntityCloseToEdge, i_riverEntity);
}

void LMMessageRouter::PostStartGameButtonPressed()
{
	gMessageRouter->Post(&Message::StartGameButtonPressed);
}

void LMMessageRouter::PostTakeImmediatePlantFood()
{
	gMessageRouter->Post(&Message::TakeImmediatePlantFood);
}

void LMMessageRouter::PostWorldMapSwitchedWorlds(WorldData* i_worldData)
{
	gMessageRouter->Post(&Message::WorldMapSwitchedWorlds, i_worldData);
}

void LMMessageRouter::PostBlockGravestoneSpawning(Sexy::Point const& i_point, bool* i_flag)
{
	gMessageRouter->Post(&Message::BlockGravestoneSpawning, i_point, i_flag);
}

void LMMessageRouter::PostCoinsPurchasedFromStore(int i_value)
{
	gMessageRouter->Post(&Message::CoinsPurchasedFromStore, i_value);
}

void LMMessageRouter::PostCollectableTryToCollect(Collectable* i_collectable)
{
	gMessageRouter->Post(&Message::CollectableTryToCollect, i_collectable);
}

void LMMessageRouter::PostDangerRoomCardPurchased(int i_value)
{
	gMessageRouter->Post(&Message::DangerRoomCardPurchased, i_value);
}

void LMMessageRouter::PostEliminateColorDisappear(int i_value, int i_value2)
{
	gMessageRouter->Post(&Message::EliminateColorDisappear, i_value, i_value2);
}

void LMMessageRouter::PostEliminateFenceDestroyed(int i_value, int i_value2, int i_value3)
{
	gMessageRouter->Post(&Message::EliminateFenceDestroyed, i_value, i_value2, i_value3);
}

void LMMessageRouter::PostFireSingleHandedRockets()
{
	gMessageRouter->Post(&Message::FireSingleHandedRockets);
}

void LMMessageRouter::PostGetDangerRoomLootReward(int i_value, int i_value2, std::vector<PlantInfo, std::allocator<PlantInfo> >& i_plantInfo)
{
	gMessageRouter->Post(&Message::GetDangerRoomLootReward, i_value, i_value2, i_plantInfo);
}

void LMMessageRouter::PostLoginiCloudServerFinish(bool i_flag)
{
	gMessageRouter->Post(&Message::LoginiCloudServerFinish, i_flag);
}

void LMMessageRouter::PostPlantGiftPaymentSuccess()
{
	gMessageRouter->Post(&Message::PlantGiftPaymentSuccess);
}

void LMMessageRouter::PostProfileAboutToBeDeleted(Sexy::RtWeakPtr<PlayerInfo> const& i_playerInfo)
{
	gMessageRouter->Post(&Message::ProfileAboutToBeDeleted, i_playerInfo);
}

void LMMessageRouter::PostProfileIconPictureTaken(PlayerInfo const* i_playerInfo, Sexy::MemoryImage* i_memoryImage)
{
	gMessageRouter->Post(&Message::ProfileIconPictureTaken, i_playerInfo, i_memoryImage);
}

void LMMessageRouter::PostRechargeCurrencyChanged()
{
	gMessageRouter->Post(&Message::RechargeCurrencyChanged);
}

void LMMessageRouter::PostRefreshCurrentPlantList()
{
	gMessageRouter->Post(&Message::RefreshCurrentPlantList);
}

void LMMessageRouter::PostStarLevelChallengeStart()
{
	gMessageRouter->Post(&Message::StarLevelChallengeStart);
}

void LMMessageRouter::PostStreetLampEndFoodEffect()
{
	gMessageRouter->Post(&Message::StreetLampEndFoodEffect);
}

void LMMessageRouter::PostWaveStartCreatZombieEnd()
{
	gMessageRouter->Post(&Message::WaveStartCreatZombieEnd);
}

void LMMessageRouter::PostAcornProjectileDestoryed(AcornProjectile* i_acornProjectile)
{
	gMessageRouter->Post(&Message::AcornProjectileDestoryed, i_acornProjectile);
}

void LMMessageRouter::PostEliminateShieldDestroyed(int i_value)
{
	gMessageRouter->Post(&Message::EliminateShieldDestroyed, i_value);
}

void LMMessageRouter::PostFirstTreasureYetiSpawned()
{
	gMessageRouter->Post(&Message::FirstTreasureYetiSpawned);
}

void LMMessageRouter::PostFreeplantingCheatEnabled()
{
	gMessageRouter->Post(&Message::FreeplantingCheatEnabled);
}

void LMMessageRouter::PostGatherPlantedPacketCount(std::string const& i_name, int* i_value)
{
	gMessageRouter->Post(&Message::GatherPlantedPacketCount, i_name, i_value);
}

void LMMessageRouter::PostPlantfoodGrabbedWhenFull(CollectablePlantfood* i_collectablePlantfood)
{
	gMessageRouter->Post(&Message::PlantfoodGrabbedWhenFull, i_collectablePlantfood);
}

void LMMessageRouter::PostRefreshOtherLevelButtons(int i_value)
{
	gMessageRouter->Post(&Message::RefreshOtherLevelButtons, i_value);
}

void LMMessageRouter::PostRefreshSkillButtonRender()
{
	gMessageRouter->Post(&Message::RefreshSkillButtonRender);
}

void LMMessageRouter::PostRiverCrossingHandleTouch(int i_value)
{
	gMessageRouter->Post(&Message::RiverCrossingHandleTouch, i_value);
}

void LMMessageRouter::PostSnakeRunOutBorderWorning()
{
	gMessageRouter->Post(&Message::SnakeRunOutBorderWorning);
}

void LMMessageRouter::PostSpeedChangeButtonPressed(float i_value)
{
	gMessageRouter->Post(&Message::SpeedChangeButtonPressed, i_value);
}

void LMMessageRouter::PostStarLevelChallengeCancel()
{
	gMessageRouter->Post(&Message::StarLevelChallengeCancel);
}

void LMMessageRouter::PostSyncProfileSummaryFinish(bool i_flag)
{
	gMessageRouter->Post(&Message::SyncProfileSummaryFinish, i_flag);
}

void LMMessageRouter::PostWorldMapTutorialFinished()
{
	gMessageRouter->Post(&Message::WorldMapTutorialFinished);
}

void LMMessageRouter::PostContentDownloaderFinished()
{
	gMessageRouter->Post(&Message::ContentDownloaderFinished);
}

void LMMessageRouter::PostExplorerTorchExtinguished(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::ExplorerTorchExtinguished, i_zombie);
}

void LMMessageRouter::PostFreeplantingCheatDisabled()
{
	gMessageRouter->Post(&Message::FreeplantingCheatDisabled);
}

void LMMessageRouter::PostKeygatePurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	gMessageRouter->Post(&Message::KeygatePurchasedFromStore, i_magentoProductProps);
}

void LMMessageRouter::PostPlantGrowthAndDecayPaused()
{
	gMessageRouter->Post(&Message::PlantGrowthAndDecayPaused);
}

void LMMessageRouter::PostProgressMeterSetFlagCount(int i_value)
{
	gMessageRouter->Post(&Message::ProgressMeterSetFlagCount, i_value);
}

void LMMessageRouter::PostReadyForFlameExtinguished()
{
	gMessageRouter->Post(&Message::ReadyForFlameExtinguished);
}

void LMMessageRouter::PostSyncProfileToServerFinish(bool i_flag)
{
	gMessageRouter->Post(&Message::SyncProfileToServerFinish, i_flag);
}

void LMMessageRouter::PostTangleKelpSwallowedZombie(Zombie* i_zombie)
{
	gMessageRouter->Post(&Message::TangleKelpSwallowedZombie, i_zombie);
}

void LMMessageRouter::PostBattleStatementUIMouseDown()
{
	gMessageRouter->Post(&Message::BattleStatementUIMouseDown);
}

void LMMessageRouter::PostChangeStoreDisplayerButton()
{
	gMessageRouter->Post(&Message::ChangeStoreDisplayerButton);
}

void LMMessageRouter::PostCollectableSpawnedFromVase(Collectable* i_collectable)
{
	gMessageRouter->Post(&Message::CollectableSpawnedFromVase, i_collectable);
}

void LMMessageRouter::PostDodoRiderGoWithFloatingIce(float i_value)
{
	gMessageRouter->Post(&Message::DodoRiderGoWithFloatingIce, i_value);
}

void LMMessageRouter::PostGatherPlantingRestrictions(Sexy::Point const& i_point, PlantType const* i_plantType, std::vector<PlantingReason, std::allocator<PlantingReason> >* i_plantingReason)
{
	gMessageRouter->Post(&Message::GatherPlantingRestrictions, i_point, i_plantType, i_plantingReason);
}

void LMMessageRouter::PostPlantConvertedToProjectile(Plant* i_plant)
{
	gMessageRouter->Post(&Message::PlantConvertedToProjectile, i_plant);
}

void LMMessageRouter::PostPlantGrowthAndDecayResumed()
{
	gMessageRouter->Post(&Message::PlantGrowthAndDecayResumed);
}

void LMMessageRouter::PostProfileSummarySelectResult(int i_value)
{
	gMessageRouter->Post(&Message::ProfileSummarySelectResult, i_value);
}

void LMMessageRouter::PostProgressMeterSetPercentage(unsigned char i_value)
{
	gMessageRouter->Post(&Message::ProgressMeterSetPercentage, i_value);
}

void LMMessageRouter::PostStargatePurchasedFromStore(MagentoProductProps* i_magentoProductProps)
{
	gMessageRouter->Post(&Message::StargatePurchasedFromStore, i_magentoProductProps);
}

void LMMessageRouter::PostTreasureYetiTutorialFailed()
{
	gMessageRouter->Post(&Message::TreasureYetiTutorialFailed);
}

void LMMessageRouter::PostZombieIceAgeChiefSpwanWind(int i_value)
{
	gMessageRouter->Post(&Message::ZombieIceAgeChiefSpwanWind, i_value);
}

void LMMessageRouter::PostZombieWarningEffectStarted()
{
	gMessageRouter->Post(&Message::ZombieWarningEffectStarted);
}

void LMMessageRouter::PostCollectableSeedRainFinished(CollectableSeedRain* i_collectableSeedRain)
{
	gMessageRouter->Post(&Message::CollectableSeedRainFinished, i_collectableSeedRain);
}

void LMMessageRouter::PostFestivalGameModeCountChange()
{
	gMessageRouter->Post(&Message::FestivalGameModeCountChange);
}

void LMMessageRouter::PostPlayFloatingIceCarryingAnim()
{
	gMessageRouter->Post(&Message::PlayFloatingIceCarryingAnim);
}

void LMMessageRouter::PostStarvingChomperEatDodorider(StarvingChomper* i_starvingChomper)
{
	gMessageRouter->Post(&Message::StarvingChomperEatDodorider, i_starvingChomper);
}

void LMMessageRouter::PostSyncProfileFromServerFinish(bool i_flag)
{
	gMessageRouter->Post(&Message::SyncProfileFromServerFinish, i_flag);
}

void LMMessageRouter::PostChallengeModuleGameplayEnded()
{
	gMessageRouter->Post(&Message::ChallengeModuleGameplayEnded);
}

void LMMessageRouter::PostCloseCurrentGemProductNotice(std::string const& i_name)
{
	gMessageRouter->Post(&Message::CloseCurrentGemProductNotice, i_name);
}

void LMMessageRouter::PostCollectableCollectionStarted(Collectable* i_collectable)
{
	gMessageRouter->Post(&Message::CollectableCollectionStarted, i_collectable);
}

void LMMessageRouter::PostDodoRiderRunOutBorderWorning()
{
	gMessageRouter->Post(&Message::DodoRiderRunOutBorderWorning);
}

void LMMessageRouter::PostBossSetAbsoluteFillPercentage(float i_value)
{
	gMessageRouter->Post(&Message::BossSetAbsoluteFillPercentage, i_value);
}

void LMMessageRouter::PostCollectableCollectionFinished(Collectable* i_collectable)
{
	gMessageRouter->Post(&Message::CollectableCollectionFinished, i_collectable);
}

void LMMessageRouter::PostProcessRedPackLeaderBoardInfo(S2C_ICloud_RedPackLeaderBoard const* i_s2C_ICloud_RedPackLeaderBoard)
{
	gMessageRouter->Post(&Message::ProcessRedPackLeaderBoardInfo, i_s2C_ICloud_RedPackLeaderBoard);
}

void LMMessageRouter::PostRechargeCheckOnServerComplete()
{
	gMessageRouter->Post(&Message::RechargeCheckOnServerComplete);
}

void LMMessageRouter::PostLevelUpTutorialFinishFirstStep()
{
	gMessageRouter->Post(&Message::LevelUpTutorialFinishFirstStep);
}

void LMMessageRouter::PostToolAppliedPlantfoodToGridItem(GridItem* i_gridItem)
{
	gMessageRouter->Post(&Message::ToolAppliedPlantfoodToGridItem, i_gridItem);
}

void LMMessageRouter::PostVaseBreakerEndlessWaveComplete()
{
	gMessageRouter->Post(&Message::VaseBreakerEndlessWaveComplete);
}

void LMMessageRouter::PostGameCenterAuthenticationChanged(bool i_flag)
{
	gMessageRouter->Post(&Message::GameCenterAuthenticationChanged, i_flag);
}

void LMMessageRouter::PostViewBoardOrZombiesButtonPressed()
{
	gMessageRouter->Post(&Message::ViewBoardOrZombiesButtonPressed);
}

void LMMessageRouter::PostPlantBloverBlowAwayJetpackZombie()
{
	gMessageRouter->Post(&Message::PlantBloverBlowAwayJetpackZombie);
}

void LMMessageRouter::PostGridItemPlantConditionTargetKilled(GridItem* i_gridItem)
{
	gMessageRouter->Post(&Message::GridItemPlantConditionTargetKilled, i_gridItem);
}

void LMMessageRouter::PostGatherPlantlessPlantingRestrictions(Sexy::Point const& i_point, std::vector<PlantingReason, std::allocator<PlantingReason> >* i_plantingReason)
{
	gMessageRouter->Post(&Message::GatherPlantlessPlantingRestrictions, i_point, i_plantingReason);
}

void LMMessageRouter::PostProgressMeterSetCurrentDisplayPercentage(unsigned char i_value)
{
	gMessageRouter->Post(&Message::ProgressMeterSetCurrentDisplayPercentage, i_value);
}

void LMMessageRouter::PostFake(int i_value)
{
	gMessageRouter->Post(&Message::Fake, i_value);
}

void LMMessageRouter::PostGift(std::string const& i_name, int i_value)
{
	gMessageRouter->Post(&Message::Gift, i_name, i_value);
}

/////////////// Reflection ///////////////

void* LMMessageRouter::LuaAccessorySaleComplete = (void*)&Message::AccessorySaleComplete;
void* LMMessageRouter::LuaAccountIdChanged = (void*)&Message::AccountIdChanged;
void* LMMessageRouter::LuaAcornProjectileDestoryed = (void*)&Message::AcornProjectileDestoryed;
void* LMMessageRouter::LuaActionComplete = (void*)&Message::ActionComplete;
void* LMMessageRouter::LuaAppEnteredBackground = (void*)&Message::AppEnteredBackground;
void* LMMessageRouter::LuaAppLostFocus = (void*)&Message::AppLostFocus;
void* LMMessageRouter::LuaAppResumeFocus = (void*)&Message::AppResumeFocus;
void* LMMessageRouter::LuaAvatarPiecesAdd = (void*)&Message::AvatarPiecesAdd;
void* LMMessageRouter::LuaBananaLaunched = (void*)&Message::BananaLaunched;
void* LMMessageRouter::LuaBananaSelected = (void*)&Message::BananaSelected;
void* LMMessageRouter::LuaBananaTappedOnCooldown = (void*)&Message::BananaTappedOnCooldown;
void* LMMessageRouter::LuaBattleStatementUIMouseDown = (void*)&Message::BattleStatementUIMouseDown;
void* LMMessageRouter::LuaBeachWaveChangeColor = (void*)&Message::BeachWaveChangeColor;
void* LMMessageRouter::LuaBindAskForMerge = (void*)&Message::BindAskForMerge;
void* LMMessageRouter::LuaBlockGravestoneSpawning = (void*)&Message::BlockGravestoneSpawning;
void* LMMessageRouter::LuaBoardRegionResized = (void*)&Message::BoardRegionResized;
void* LMMessageRouter::LuaBombTriggered = (void*)&Message::BombTriggered;
void* LMMessageRouter::LuaBombUnlocked = (void*)&Message::BombUnlocked;
void* LMMessageRouter::LuaBossChangePhase = (void*)&Message::BossChangePhase;
void* LMMessageRouter::LuaBossFlashDamage = (void*)&Message::BossFlashDamage;
void* LMMessageRouter::LuaBossPowerWin = (void*)&Message::BossPowerWin;
void* LMMessageRouter::LuaBossSetAbsoluteFillPercentage = (void*)&Message::BossSetAbsoluteFillPercentage;
void* LMMessageRouter::LuaBossSetCurrentPhase = (void*)&Message::BossSetCurrentPhase;
void* LMMessageRouter::LuaBossSetPhaseCount = (void*)&Message::BossSetPhaseCount;
void* LMMessageRouter::LuaBossSetPhasePercentage = (void*)&Message::BossSetPhasePercentage;
void* LMMessageRouter::LuaBossShowProgressMeter = (void*)&Message::BossShowProgressMeter;
void* LMMessageRouter::LuaBrainDie = (void*)&Message::BrainDie;
void* LMMessageRouter::LuaBuyItemCancel = (void*)&Message::BuyItemCancel;
void* LMMessageRouter::LuaBuyItemOK = (void*)&Message::BuyItemOK;
void* LMMessageRouter::LuaBuyItemPaySuccess = (void*)&Message::BuyItemPaySuccess;
void* LMMessageRouter::LuaBuyNewerPresent = (void*)&Message::BuyNewerPresent;
void* LMMessageRouter::LuaBuyTimeMetrics = (void*)&Message::BuyTimeMetrics;
void* LMMessageRouter::LuaCardPlayBuyFinish = (void*)&Message::CardPlayBuyFinish;
void* LMMessageRouter::LuaCardPlayClose = (void*)&Message::CardPlayClose;
void* LMMessageRouter::LuaCartInstanceEvent = (void*)&Message::CartInstanceEvent;
void* LMMessageRouter::LuaChallengeFailed = (void*)&Message::ChallengeFailed;
void* LMMessageRouter::LuaChallengeModuleGameplayEnded = (void*)&Message::ChallengeModuleGameplayEnded;
void* LMMessageRouter::LuaChangeStoreDisplayerButton = (void*)&Message::ChangeStoreDisplayerButton;
void* LMMessageRouter::LuaChargePay = (void*)&Message::ChargePay;
void* LMMessageRouter::LuaCheckInvisibleZombie = (void*)&Message::CheckInvisibleZombie;
void* LMMessageRouter::LuaCheckMapChooseDialog = (void*)&Message::CheckMapChooseDialog;
void* LMMessageRouter::LuaCheckUpdateClick = (void*)&Message::CheckUpdateClick;
void* LMMessageRouter::LuaCheckValidChooseDialog = (void*)&Message::CheckValidChooseDialog;
void* LMMessageRouter::LuaChooseUpdateResult = (void*)&Message::ChooseUpdateResult;
void* LMMessageRouter::LuaClearBoard = (void*)&Message::ClearBoard;
void* LMMessageRouter::LuaCloseCurrentGemProductNotice = (void*)&Message::CloseCurrentGemProductNotice;
void* LMMessageRouter::LuaCoinCurrencyChanged = (void*)&Message::CoinCurrencyChanged;
void* LMMessageRouter::LuaCoinCurrencyFakeBanked = (void*)&Message::CoinCurrencyFakeBanked;
void* LMMessageRouter::LuaCoinCurrencySpawned = (void*)&Message::CoinCurrencySpawned;
void* LMMessageRouter::LuaCoinFakeSpawned = (void*)&Message::CoinFakeSpawned;
void* LMMessageRouter::LuaCoinSpawned = (void*)&Message::CoinSpawned;
void* LMMessageRouter::LuaCoinUse = (void*)&Message::CoinUse;
void* LMMessageRouter::LuaCoinsPurchasedFromStore = (void*)&Message::CoinsPurchasedFromStore;
void* LMMessageRouter::LuaColMissWalrus = (void*)&Message::ColMissWalrus;
void* LMMessageRouter::LuaCollectableCollectionFinished = (void*)&Message::CollectableCollectionFinished;
void* LMMessageRouter::LuaCollectableCollectionStarted = (void*)&Message::CollectableCollectionStarted;
void* LMMessageRouter::LuaCollectableExpired = (void*)&Message::CollectableExpired;
void* LMMessageRouter::LuaCollectableSeedRainFinished = (void*)&Message::CollectableSeedRainFinished;
void* LMMessageRouter::LuaCollectableSpawnedFromVase = (void*)&Message::CollectableSpawnedFromVase;
void* LMMessageRouter::LuaCollectableTryToCollect = (void*)&Message::CollectableTryToCollect;
void* LMMessageRouter::LuaContentDownloaderFinished = (void*)&Message::ContentDownloaderFinished;
void* LMMessageRouter::LuaConveyorAddSeed = (void*)&Message::ConveyorAddSeed;
void* LMMessageRouter::LuaConveyorPickingSeed = (void*)&Message::ConveyorPickingSeed;
void* LMMessageRouter::LuaConveyorRemoveSeed = (void*)&Message::ConveyorRemoveSeed;
void* LMMessageRouter::LuaCursorAdded = (void*)&Message::CursorAdded;
void* LMMessageRouter::LuaCursorDestroyed = (void*)&Message::CursorDestroyed;
void* LMMessageRouter::LuaDLCRecord = (void*)&Message::DLCRecord;
void* LMMessageRouter::LuaDangerRoomAwardGet = (void*)&Message::DangerRoomAwardGet;
void* LMMessageRouter::LuaDangerRoomCardPurchased = (void*)&Message::DangerRoomCardPurchased;
void* LMMessageRouter::LuaDangerRoomFinish = (void*)&Message::DangerRoomFinish;
void* LMMessageRouter::LuaDangerRoomLevelEnded = (void*)&Message::DangerRoomLevelEnded;
void* LMMessageRouter::LuaDangerRoomReady = (void*)&Message::DangerRoomReady;
void* LMMessageRouter::LuaDangerRoomWaveFinish = (void*)&Message::DangerRoomWaveFinish;
void* LMMessageRouter::LuaDangerRoomWaveStart = (void*)&Message::DangerRoomWaveStart;
void* LMMessageRouter::LuaDecompress = (void*)&Message::Decompress;
void* LMMessageRouter::LuaDisplayLevelSelect = (void*)&Message::DisplayLevelSelect;
void* LMMessageRouter::LuaDisplaySelectButton = (void*)&Message::DisplaySelectButton;
void* LMMessageRouter::LuaDodoRiderDied = (void*)&Message::DodoRiderDied;
void* LMMessageRouter::LuaDodoRiderDiedForIntro = (void*)&Message::DodoRiderDiedForIntro;
void* LMMessageRouter::LuaDodoRiderDying = (void*)&Message::DodoRiderDying;
void* LMMessageRouter::LuaDodoRiderGoWithFloatingIce = (void*)&Message::DodoRiderGoWithFloatingIce;
void* LMMessageRouter::LuaDodoRiderLanding = (void*)&Message::DodoRiderLanding;
void* LMMessageRouter::LuaDodoRiderRunOutBorderWorning = (void*)&Message::DodoRiderRunOutBorderWorning;
void* LMMessageRouter::LuaDodoriderJumpIntoRiver = (void*)&Message::DodoriderJumpIntoRiver;
void* LMMessageRouter::LuaDodoriderKilled = (void*)&Message::DodoriderKilled;
void* LMMessageRouter::LuaDownloadUpdateVersion = (void*)&Message::DownloadUpdateVersion;
void* LMMessageRouter::LuaDownloaderCompleted = (void*)&Message::DownloaderCompleted;
void* LMMessageRouter::LuaDownloaderCompletedAll = (void*)&Message::DownloaderCompletedAll;
void* LMMessageRouter::LuaDownloaderError = (void*)&Message::DownloaderError;
void* LMMessageRouter::LuaEliminateBlocked = (void*)&Message::EliminateBlocked;
void* LMMessageRouter::LuaEliminateColorDisappear = (void*)&Message::EliminateColorDisappear;
void* LMMessageRouter::LuaEliminateFenceDestroyed = (void*)&Message::EliminateFenceDestroyed;
void* LMMessageRouter::LuaEliminateOnce = (void*)&Message::EliminateOnce;
void* LMMessageRouter::LuaEliminateShieldDestroyed = (void*)&Message::EliminateShieldDestroyed;
void* LMMessageRouter::LuaEnableGridItems = (void*)&Message::EnableGridItems;
void* LMMessageRouter::LuaEventPurchase = (void*)&Message::EventPurchase;
void* LMMessageRouter::LuaExchangeComplete = (void*)&Message::ExchangeComplete;
void* LMMessageRouter::LuaExplorerTorchExtinguished = (void*)&Message::ExplorerTorchExtinguished;
void* LMMessageRouter::LuaFake = (void*)&Message::Fake;
void* LMMessageRouter::LuaFestivalGameModeCountChange = (void*)&Message::FestivalGameModeCountChange;
void* LMMessageRouter::LuaFetchVersionComplete = (void*)&Message::FetchVersionComplete;
void* LMMessageRouter::LuaFinalWave = (void*)&Message::FinalWave;
void* LMMessageRouter::LuaFireGourdIsHit = (void*)&Message::FireGourdIsHit;
void* LMMessageRouter::LuaFireSingleHandedRockets = (void*)&Message::FireSingleHandedRockets;
void* LMMessageRouter::LuaFirstTreasureYetiSpawned = (void*)&Message::FirstTreasureYetiSpawned;
void* LMMessageRouter::LuaFlagWaveTriggered = (void*)&Message::FlagWaveTriggered;
void* LMMessageRouter::LuaForceReloadData = (void*)&Message::ForceReloadData;
void* LMMessageRouter::LuaFreeplantingCheatDisabled = (void*)&Message::FreeplantingCheatDisabled;
void* LMMessageRouter::LuaFreeplantingCheatEnabled = (void*)&Message::FreeplantingCheatEnabled;
void* LMMessageRouter::LuaGachaTutorialFinished = (void*)&Message::GachaTutorialFinished;
void* LMMessageRouter::LuaGameBegin = (void*)&Message::GameBegin;
void* LMMessageRouter::LuaGameCenterAuthenticationChanged = (void*)&Message::GameCenterAuthenticationChanged;
void* LMMessageRouter::LuaGameCharge = (void*)&Message::GameCharge;
void* LMMessageRouter::LuaGameEnd = (void*)&Message::GameEnd;
void* LMMessageRouter::LuaGameLoad = (void*)&Message::GameLoad;
void* LMMessageRouter::LuaGameLost = (void*)&Message::GameLost;
void* LMMessageRouter::LuaGameObjectSerializedIn = (void*)&Message::GameObjectSerializedIn;
void* LMMessageRouter::LuaGamePaused = (void*)&Message::GamePaused;
void* LMMessageRouter::LuaGameReady = (void*)&Message::GameReady;
void* LMMessageRouter::LuaGameStart = (void*)&Message::GameStart;
void* LMMessageRouter::LuaGameUnpaused = (void*)&Message::GameUnpaused;
void* LMMessageRouter::LuaGameWon = (void*)&Message::GameWon;
void* LMMessageRouter::LuaGameplayEnded = (void*)&Message::GameplayEnded;
void* LMMessageRouter::LuaGargantuarDefeated = (void*)&Message::GargantuarDefeated;
void* LMMessageRouter::LuaGateUnLock = (void*)&Message::GateUnLock;
void* LMMessageRouter::LuaGatherPlantedPacketCount = (void*)&Message::GatherPlantedPacketCount;
void* LMMessageRouter::LuaGatherPlantingRestrictions = (void*)&Message::GatherPlantingRestrictions;
void* LMMessageRouter::LuaGatherPlantlessPlantingRestrictions = (void*)&Message::GatherPlantlessPlantingRestrictions;
void* LMMessageRouter::LuaGemCompensation = (void*)&Message::GemCompensation;
void* LMMessageRouter::LuaGemCurrencyAdd = (void*)&Message::GemCurrencyAdd;
void* LMMessageRouter::LuaGemCurrencyBanked = (void*)&Message::GemCurrencyBanked;
void* LMMessageRouter::LuaGemCurrencyChanged = (void*)&Message::GemCurrencyChanged;
void* LMMessageRouter::LuaGemCurrencyFakeBanked = (void*)&Message::GemCurrencyFakeBanked;
void* LMMessageRouter::LuaGemFakeSpawned = (void*)&Message::GemFakeSpawned;
void* LMMessageRouter::LuaGemsPurchasedFromStore = (void*)&Message::GemsPurchasedFromStore;
void* LMMessageRouter::LuaGetCoinsFromPlantBag = (void*)&Message::GetCoinsFromPlantBag;
void* LMMessageRouter::LuaGetDangerRoomLootReward = (void*)&Message::GetDangerRoomLootReward;
void* LMMessageRouter::LuaGetFreeGems = (void*)&Message::GetFreeGems;
void* LMMessageRouter::LuaGetGachaReward = (void*)&Message::GetGachaReward;
void* LMMessageRouter::LuaGetRechargeGems = (void*)&Message::GetRechargeGems;
void* LMMessageRouter::LuaGetReward = (void*)&Message::GetReward;
void* LMMessageRouter::LuaGetUpdateReward = (void*)&Message::GetUpdateReward;
void* LMMessageRouter::LuaGift = (void*)&Message::Gift;
void* LMMessageRouter::LuaGoldCanOpen = (void*)&Message::GoldCanOpen;
void* LMMessageRouter::LuaGravestoneCreated = (void*)&Message::GravestoneCreated;
void* LMMessageRouter::LuaGravestoneDestroyed = (void*)&Message::GravestoneDestroyed;
void* LMMessageRouter::LuaGridItemPlantConditionTargetKilled = (void*)&Message::GridItemPlantConditionTargetKilled;
void* LMMessageRouter::LuaHolonutWillDie = (void*)&Message::HolonutWillDie;
void* LMMessageRouter::LuaHugeWave = (void*)&Message::HugeWave;
void* LMMessageRouter::LuaHugeWaveComing = (void*)&Message::HugeWaveComing;
void* LMMessageRouter::LuaHurrikaleWind = (void*)&Message::HurrikaleWind;
void* LMMessageRouter::LuaInstallUpdateVersion = (void*)&Message::InstallUpdateVersion;
void* LMMessageRouter::LuaIntroNarrativeStarted = (void*)&Message::IntroNarrativeStarted;
void* LMMessageRouter::LuaItemCoinPurchase = (void*)&Message::ItemCoinPurchase;
void* LMMessageRouter::LuaItemExChange = (void*)&Message::ItemExChange;
void* LMMessageRouter::LuaItemPurchase = (void*)&Message::ItemPurchase;
void* LMMessageRouter::LuaItemPurchasedFromStore = (void*)&Message::ItemPurchasedFromStore;
void* LMMessageRouter::LuaKeyCurrencyChanged = (void*)&Message::KeyCurrencyChanged;
void* LMMessageRouter::LuaKeygatePurchasedFromStore = (void*)&Message::KeygatePurchasedFromStore;
void* LMMessageRouter::LuaKillChooseDialog = (void*)&Message::KillChooseDialog;
void* LMMessageRouter::LuaLeafCurrencyChanged = (void*)&Message::LeafCurrencyChanged;
void* LMMessageRouter::LuaLevelEnded = (void*)&Message::LevelEnded;
void* LMMessageRouter::LuaLevelLoadComplete = (void*)&Message::LevelLoadComplete;
void* LMMessageRouter::LuaLevelRewardDropped = (void*)&Message::LevelRewardDropped;
void* LMMessageRouter::LuaLevelStarting = (void*)&Message::LevelStarting;
void* LMMessageRouter::LuaLevelUpTutorialFinishFirstStep = (void*)&Message::LevelUpTutorialFinishFirstStep;
void* LMMessageRouter::LuaLilyPadDied = (void*)&Message::LilyPadDied;
void* LMMessageRouter::LuaLineUnlock = (void*)&Message::LineUnlock;
void* LMMessageRouter::LuaLoginiCloudServerFinish = (void*)&Message::LoginiCloudServerFinish;
void* LMMessageRouter::LuaLuaNotifyGeneral = (void*)&Message::LuaNotifyGeneral;
void* LMMessageRouter::LuaMainMenuLoaded = (void*)&Message::MainMenuLoaded;
void* LMMessageRouter::LuaMissTarget = (void*)&Message::MissTarget;
void* LMMessageRouter::LuaMissileDropped = (void*)&Message::MissileDropped;
void* LMMessageRouter::LuaMissionFinish = (void*)&Message::MissionFinish;
void* LMMessageRouter::LuaMissionGemUse = (void*)&Message::MissionGemUse;
void* LMMessageRouter::LuaMissionGemsUse = (void*)&Message::MissionGemsUse;
void* LMMessageRouter::LuaMissionStart = (void*)&Message::MissionStart;
void* LMMessageRouter::LuaMissionUnlock = (void*)&Message::MissionUnlock;
void* LMMessageRouter::LuaMowerCreated = (void*)&Message::MowerCreated;
void* LMMessageRouter::LuaMowerDie = (void*)&Message::MowerDie;
void* LMMessageRouter::LuaMowerInitialized = (void*)&Message::MowerInitialized;
void* LMMessageRouter::LuaMowerLaunched = (void*)&Message::MowerLaunched;
void* LMMessageRouter::LuaMowerTriggered = (void*)&Message::MowerTriggered;
void* LMMessageRouter::LuaMsgError = (void*)&Message::MsgError;
void* LMMessageRouter::LuaNPCDrawed = (void*)&Message::NPCDrawed;
void* LMMessageRouter::LuaNPCFinishedEntering = (void*)&Message::NPCFinishedEntering;
void* LMMessageRouter::LuaNPCFinishedExiting = (void*)&Message::NPCFinishedExiting;
void* LMMessageRouter::LuaNPCSpawnFakeCoins = (void*)&Message::NPCSpawnFakeCoins;
void* LMMessageRouter::LuaNewWaveStarting = (void*)&Message::NewWaveStarting;
void* LMMessageRouter::LuaNextWaveButtonPressed = (void*)&Message::NextWaveButtonPressed;
void* LMMessageRouter::LuaNoticeAccessoryUIClose = (void*)&Message::NoticeAccessoryUIClose;
void* LMMessageRouter::LuaNoticeMainUI = (void*)&Message::NoticeMainUI;
void* LMMessageRouter::LuaNoticeZombieWarning = (void*)&Message::NoticeZombieWarning;
void* LMMessageRouter::LuaNotifyWhenChanged = (void*)&Message::NotifyWhenChanged;
void* LMMessageRouter::LuaOakArrowAdd = (void*)&Message::OakArrowAdd;
void* LMMessageRouter::LuaOakArrowAutoReload = (void*)&Message::OakArrowAutoReload;
void* LMMessageRouter::LuaOakArrowHitted = (void*)&Message::OakArrowHitted;
void* LMMessageRouter::LuaOakArrowManualReload = (void*)&Message::OakArrowManualReload;
void* LMMessageRouter::LuaOakArrowTouch = (void*)&Message::OakArrowTouch;
void* LMMessageRouter::LuaOakHeadShoot = (void*)&Message::OakHeadShoot;
void* LMMessageRouter::LuaOakShootTouch = (void*)&Message::OakShootTouch;
void* LMMessageRouter::LuaOpenUI = (void*)&Message::OpenUI;
void* LMMessageRouter::LuaOutroNarrativeStarted = (void*)&Message::OutroNarrativeStarted;
void* LMMessageRouter::LuaPatchEvent = (void*)&Message::PatchEvent;
void* LMMessageRouter::LuaPauseButtonPressed = (void*)&Message::PauseButtonPressed;
void* LMMessageRouter::LuaPersistorLoadComplete = (void*)&Message::PersistorLoadComplete;
void* LMMessageRouter::LuaPlantAbsorbed = (void*)&Message::PlantAbsorbed;
void* LMMessageRouter::LuaPlantAdded = (void*)&Message::PlantAdded;
void* LMMessageRouter::LuaPlantAttacked = (void*)&Message::PlantAttacked;
void* LMMessageRouter::LuaPlantBloverBlowAwayJetpackZombie = (void*)&Message::PlantBloverBlowAwayJetpackZombie;
void* LMMessageRouter::LuaPlantConvertedToProjectile = (void*)&Message::PlantConvertedToProjectile;
void* LMMessageRouter::LuaPlantCostChanged = (void*)&Message::PlantCostChanged;
void* LMMessageRouter::LuaPlantDamageTaken = (void*)&Message::PlantDamageTaken;
void* LMMessageRouter::LuaPlantDestory = (void*)&Message::PlantDestory;
void* LMMessageRouter::LuaPlantDied = (void*)&Message::PlantDied;
void* LMMessageRouter::LuaPlantDiedBy = (void*)&Message::PlantDiedBy;
void* LMMessageRouter::LuaPlantFire = (void*)&Message::PlantFire;
void* LMMessageRouter::LuaPlantFoodEnd = (void*)&Message::PlantFoodEnd;
void* LMMessageRouter::LuaPlantFoodStart = (void*)&Message::PlantFoodStart;
void* LMMessageRouter::LuaPlantFrost = (void*)&Message::PlantFrost;
void* LMMessageRouter::LuaPlantGiftPaymentSuccess = (void*)&Message::PlantGiftPaymentSuccess;
void* LMMessageRouter::LuaPlantGrowthAndDecayPaused = (void*)&Message::PlantGrowthAndDecayPaused;
void* LMMessageRouter::LuaPlantGrowthAndDecayResumed = (void*)&Message::PlantGrowthAndDecayResumed;
void* LMMessageRouter::LuaPlantIcecubed = (void*)&Message::PlantIcecubed;
void* LMMessageRouter::LuaPlantLevelUp = (void*)(void (*)(std::string const&, int))&Message::PlantLevelUp;
void* LMMessageRouter::LuaPlantPackageBuy = (void*)&Message::PlantPackageBuy;
void* LMMessageRouter::LuaPlantPlanted = (void*)&Message::PlantPlanted;
void* LMMessageRouter::LuaPlantPlantfooded = (void*)&Message::PlantPlantfooded;
void* LMMessageRouter::LuaPlantShoveled = (void*)&Message::PlantShoveled;
void* LMMessageRouter::LuaPlantSmashedToDeath = (void*)&Message::PlantSmashedToDeath;
void* LMMessageRouter::LuaPlantTouch = (void*)&Message::PlantTouch;
void* LMMessageRouter::LuaPlantTrialBuy = (void*)&Message::PlantTrialBuy;
void* LMMessageRouter::LuaPlantUnLockByStar = (void*)&Message::PlantUnLockByStar;
void* LMMessageRouter::LuaPlantUnlockFragment = (void*)&Message::PlantUnlockFragment;
void* LMMessageRouter::LuaPlantUnlocked = (void*)&Message::PlantUnlocked;
void* LMMessageRouter::LuaPlantUpgradeSpawned = (void*)&Message::PlantUpgradeSpawned;
void* LMMessageRouter::LuaPlantUpgradeTouch = (void*)&Message::PlantUpgradeTouch;
void* LMMessageRouter::LuaPlantUpgraded = (void*)&Message::PlantUpgraded;
void* LMMessageRouter::LuaPlantfoodButtonPrimed = (void*)&Message::PlantfoodButtonPrimed;
void* LMMessageRouter::LuaPlantfoodCountChanged = (void*)&Message::PlantfoodCountChanged;
void* LMMessageRouter::LuaPlantfoodGrabbed = (void*)&Message::PlantfoodGrabbed;
void* LMMessageRouter::LuaPlantfoodGrabbedWhenFull = (void*)&Message::PlantfoodGrabbedWhenFull;
void* LMMessageRouter::LuaPlantfoodPurchased = (void*)&Message::PlantfoodPurchased;
void* LMMessageRouter::LuaPlantfoodSpawned = (void*)&Message::PlantfoodSpawned;
void* LMMessageRouter::LuaPlantfoodUsed = (void*)&Message::PlantfoodUsed;
void* LMMessageRouter::LuaPlayFloatingIceCarryingAnim = (void*)&Message::PlayFloatingIceCarryingAnim;
void* LMMessageRouter::LuaPlayerLogout = (void*)&Message::PlayerLogout;
void* LMMessageRouter::LuaPlayerStarFlow = (void*)&Message::PlayerStarFlow;
void* LMMessageRouter::LuaPopAllButtonsState = (void*)&Message::PopAllButtonsState;
void* LMMessageRouter::LuaPowerupActivated = (void*)&Message::PowerupActivated;
void* LMMessageRouter::LuaPowerupDeactivated = (void*)&Message::PowerupDeactivated;
void* LMMessageRouter::LuaPowerupDeselected = (void*)&Message::PowerupDeselected;
void* LMMessageRouter::LuaPowerupEquipped = (void*)&Message::PowerupEquipped;
void* LMMessageRouter::LuaPowerupSelected = (void*)&Message::PowerupSelected;
void* LMMessageRouter::LuaPowerupWarning = (void*)&Message::PowerupWarning;
void* LMMessageRouter::LuaProcessRedPackLeaderBoardInfo = (void*)&Message::ProcessRedPackLeaderBoardInfo;
void* LMMessageRouter::LuaProfileAboutToBeDeleted = (void*)&Message::ProfileAboutToBeDeleted;
void* LMMessageRouter::LuaProfileCreated = (void*)&Message::ProfileCreated;
void* LMMessageRouter::LuaProfileIconPictureTaken = (void*)&Message::ProfileIconPictureTaken;
void* LMMessageRouter::LuaProfileListChanged = (void*)&Message::ProfileListChanged;
void* LMMessageRouter::LuaProfileSelected = (void*)&Message::ProfileSelected;
void* LMMessageRouter::LuaProfileSummarySelectResult = (void*)&Message::ProfileSummarySelectResult;
void* LMMessageRouter::LuaProgressMeterSetCurrentDisplayPercentage = (void*)&Message::ProgressMeterSetCurrentDisplayPercentage;
void* LMMessageRouter::LuaProgressMeterSetFlagCount = (void*)&Message::ProgressMeterSetFlagCount;
void* LMMessageRouter::LuaProgressMeterSetPercentage = (void*)&Message::ProgressMeterSetPercentage;
void* LMMessageRouter::LuaPuddleSpawned = (void*)&Message::PuddleSpawned;
void* LMMessageRouter::LuaPuffshroomGotPlantfood = (void*)&Message::PuffshroomGotPlantfood;
void* LMMessageRouter::LuaPurchaseDialogClosed = (void*)&Message::PurchaseDialogClosed;
void* LMMessageRouter::LuaRailcartMoved = (void*)&Message::RailcartMoved;
void* LMMessageRouter::LuaReadyForFlameExtinguished = (void*)&Message::ReadyForFlameExtinguished;
void* LMMessageRouter::LuaReadyForFuseLitEnd = (void*)&Message::ReadyForFuseLitEnd;
void* LMMessageRouter::LuaReadyForLawnItems = (void*)&Message::ReadyForLawnItems;
void* LMMessageRouter::LuaRechargeCheckOnServerComplete = (void*)&Message::RechargeCheckOnServerComplete;
void* LMMessageRouter::LuaRechargeCurrencyChanged = (void*)&Message::RechargeCurrencyChanged;
void* LMMessageRouter::LuaRedPackPurchased = (void*)&Message::RedPackPurchased;
void* LMMessageRouter::LuaReflashStoreGiftUI = (void*)&Message::ReflashStoreGiftUI;
void* LMMessageRouter::LuaRefreshAvatarCardData = (void*)&Message::RefreshAvatarCardData;
void* LMMessageRouter::LuaRefreshCardData = (void*)&Message::RefreshCardData;
void* LMMessageRouter::LuaRefreshCurrentList = (void*)&Message::RefreshCurrentList;
void* LMMessageRouter::LuaRefreshCurrentPlantList = (void*)&Message::RefreshCurrentPlantList;
void* LMMessageRouter::LuaRefreshOtherLevelButtons = (void*)&Message::RefreshOtherLevelButtons;
void* LMMessageRouter::LuaRefreshSkillButtonRender = (void*)&Message::RefreshSkillButtonRender;
void* LMMessageRouter::LuaRefreshStorePlantGift = (void*)&Message::RefreshStorePlantGift;
void* LMMessageRouter::LuaReviveClose = (void*)&Message::ReviveClose;
void* LMMessageRouter::LuaReviveSucceed = (void*)&Message::ReviveSucceed;
void* LMMessageRouter::LuaRiverCrossingHandleTouch = (void*)&Message::RiverCrossingHandleTouch;
void* LMMessageRouter::LuaRiverEntityCloseToEdge = (void*)&Message::RiverEntityCloseToEdge;
void* LMMessageRouter::LuaRowMissWalrus = (void*)&Message::RowMissWalrus;
void* LMMessageRouter::LuaSNSFlow = (void*)&Message::SNSFlow;
void* LMMessageRouter::LuaSandstormDestroyed = (void*)&Message::SandstormDestroyed;
void* LMMessageRouter::LuaSandstormSpawned = (void*)&Message::SandstormSpawned;
void* LMMessageRouter::LuaSeedPacketPlanted = (void*)&Message::SeedPacketPlanted;
void* LMMessageRouter::LuaSeedPacketTypeChanged = (void*)&Message::SeedPacketTypeChanged;
void* LMMessageRouter::LuaServerTimeReceived = (void*)&Message::ServerTimeReceived;
void* LMMessageRouter::LuaSetNextWaveVisible = (void*)&Message::SetNextWaveVisible;
void* LMMessageRouter::LuaShowNextRechargeNode = (void*)&Message::ShowNextRechargeNode;
void* LMMessageRouter::LuaSnakeAdd = (void*)&Message::SnakeAdd;
void* LMMessageRouter::LuaSnakeHandleTouchState = (void*)&Message::SnakeHandleTouchState;
void* LMMessageRouter::LuaSnakeHeadHitBody = (void*)&Message::SnakeHeadHitBody;
void* LMMessageRouter::LuaSnakeHitBlock = (void*)&Message::SnakeHitBlock;
void* LMMessageRouter::LuaSnakeRunOutBorder = (void*)&Message::SnakeRunOutBorder;
void* LMMessageRouter::LuaSnakeRunOutBorderWorning = (void*)&Message::SnakeRunOutBorderWorning;
void* LMMessageRouter::LuaSnakeSlowDown = (void*)&Message::SnakeSlowDown;
void* LMMessageRouter::LuaSpawnDodoRider = (void*)&Message::SpawnDodoRider;
void* LMMessageRouter::LuaSpawnRiverEntity = (void*)&Message::SpawnRiverEntity;
void* LMMessageRouter::LuaSpeedChangeButtonPressed = (void*)&Message::SpeedChangeButtonPressed;
void* LMMessageRouter::LuaStarCompleted = (void*)&Message::StarCompleted;
void* LMMessageRouter::LuaStarCurrencyChanged = (void*)&Message::StarCurrencyChanged;
void* LMMessageRouter::LuaStarLevelChallengeCancel = (void*)&Message::StarLevelChallengeCancel;
void* LMMessageRouter::LuaStarLevelChallengeStart = (void*)&Message::StarLevelChallengeStart;
void* LMMessageRouter::LuaStargatePurchasedFromStore = (void*)&Message::StargatePurchasedFromStore;
void* LMMessageRouter::LuaStartButtonPressed = (void*)&Message::StartButtonPressed;
void* LMMessageRouter::LuaStartGameButtonPressed = (void*)&Message::StartGameButtonPressed;
void* LMMessageRouter::LuaStartGameOffLine = (void*)&Message::StartGameOffLine;
void* LMMessageRouter::LuaStartNewVersionGame = (void*)&Message::StartNewVersionGame;
void* LMMessageRouter::LuaStartPersistorLoad = (void*)&Message::StartPersistorLoad;
void* LMMessageRouter::LuaStarvingChomperEatDodorider = (void*)&Message::StarvingChomperEatDodorider;
void* LMMessageRouter::LuaStreetLampApplyFood = (void*)&Message::StreetLampApplyFood;
void* LMMessageRouter::LuaStreetLampEndFoodEffect = (void*)&Message::StreetLampEndFoodEffect;
void* LMMessageRouter::LuaStreetLampSheep = (void*)&Message::StreetLampSheep;
void* LMMessageRouter::LuaSunAdd = (void*)&Message::SunAdd;
void* LMMessageRouter::LuaSunBankMax = (void*)&Message::SunBankMax;
void* LMMessageRouter::LuaSunBanked = (void*)&Message::SunBanked;
void* LMMessageRouter::LuaSunChanged = (void*)&Message::SunChanged;
void* LMMessageRouter::LuaSunClicked = (void*)&Message::SunClicked;
void* LMMessageRouter::LuaSunIsInsufficient = (void*)&Message::SunIsInsufficient;
void* LMMessageRouter::LuaSunProducedByPlant = (void*)&Message::SunProducedByPlant;
void* LMMessageRouter::LuaSunProducedByShovel = (void*)&Message::SunProducedByShovel;
void* LMMessageRouter::LuaSunSpawnedFromSky = (void*)&Message::SunSpawnedFromSky;
void* LMMessageRouter::LuaSunSpent = (void*)&Message::SunSpent;
void* LMMessageRouter::LuaSyncProfileFromServerFinish = (void*)&Message::SyncProfileFromServerFinish;
void* LMMessageRouter::LuaSyncProfileSummaryFinish = (void*)&Message::SyncProfileSummaryFinish;
void* LMMessageRouter::LuaSyncProfileToServerFinish = (void*)&Message::SyncProfileToServerFinish;
void* LMMessageRouter::LuaTakeImmediatePlantFood = (void*)&Message::TakeImmediatePlantFood;
void* LMMessageRouter::LuaTakePlantWeapon = (void*)&Message::TakePlantWeapon;
void* LMMessageRouter::LuaTangleKelpSwallowedZombie = (void*)&Message::TangleKelpSwallowedZombie;
void* LMMessageRouter::LuaTideChanged = (void*)&Message::TideChanged;
void* LMMessageRouter::LuaTmallClick = (void*)&Message::TmallClick;
void* LMMessageRouter::LuaToggleOverrideSet = (void*)&Message::ToggleOverrideSet;
void* LMMessageRouter::LuaToolAppliedPlantfood = (void*)&Message::ToolAppliedPlantfood;
void* LMMessageRouter::LuaToolAppliedPlantfoodToGridItem = (void*)&Message::ToolAppliedPlantfoodToGridItem;
void* LMMessageRouter::LuaToturiIgnore = (void*)&Message::ToturiIgnore;
void* LMMessageRouter::LuaTreasureYetiDefeated = (void*)&Message::TreasureYetiDefeated;
void* LMMessageRouter::LuaTreasureYetiRemoved = (void*)&Message::TreasureYetiRemoved;
void* LMMessageRouter::LuaTreasureYetiSpawned = (void*)&Message::TreasureYetiSpawned;
void* LMMessageRouter::LuaTreasureYetiTutorialFailed = (void*)&Message::TreasureYetiTutorialFailed;
void* LMMessageRouter::LuaTutorialFinish = (void*)&Message::TutorialFinish;
void* LMMessageRouter::LuaTutorialFunnelEvent = (void*)&Message::TutorialFunnelEvent;
void* LMMessageRouter::LuaUniverseMapOpened = (void*)&Message::UniverseMapOpened;
void* LMMessageRouter::LuaUpdateAccountId = (void*)&Message::UpdateAccountId;
void* LMMessageRouter::LuaVaseBreakerEndlessWaveComplete = (void*)&Message::VaseBreakerEndlessWaveComplete;
void* LMMessageRouter::LuaVaseBroken = (void*)&Message::VaseBroken;
void* LMMessageRouter::LuaViewBoardOrZombiesButtonPressed = (void*)&Message::ViewBoardOrZombiesButtonPressed;
void* LMMessageRouter::LuaWaveEnded = (void*)&Message::WaveEnded;
void* LMMessageRouter::LuaWaveStartCreatZombieEnd = (void*)&Message::WaveStartCreatZombieEnd;
void* LMMessageRouter::LuaWaveStarted = (void*)&Message::WaveStarted;
void* LMMessageRouter::LuaWavesNotify = (void*)&Message::WavesNotify;
void* LMMessageRouter::LuaWishItem = (void*)&Message::WishItem;
void* LMMessageRouter::LuaWorldMapLoadComplete = (void*)&Message::WorldMapLoadComplete;
void* LMMessageRouter::LuaWorldMapSwitchedWorlds = (void*)&Message::WorldMapSwitchedWorlds;
void* LMMessageRouter::LuaWorldMapTutorialFinished = (void*)&Message::WorldMapTutorialFinished;
void* LMMessageRouter::LuaWorldMapWorldLoaded = (void*)&Message::WorldMapWorldLoaded;
void* LMMessageRouter::LuaZombieAddedToBoard = (void*)&Message::ZombieAddedToBoard;
void* LMMessageRouter::LuaZombieBlown = (void*)&Message::ZombieBlown;
void* LMMessageRouter::LuaZombieCloseToHouse = (void*)&Message::ZombieCloseToHouse;
void* LMMessageRouter::LuaZombieDamageTaken = (void*)&Message::ZombieDamageTaken;
void* LMMessageRouter::LuaZombieDestroyed = (void*)&Message::ZombieDestroyed;
void* LMMessageRouter::LuaZombieDied = (void*)&Message::ZombieDied;
void* LMMessageRouter::LuaZombieDropHead = (void*)&Message::ZombieDropHead;
void* LMMessageRouter::LuaZombieDropLoot = (void*)&Message::ZombieDropLoot;
void* LMMessageRouter::LuaZombieFlicked = (void*)&Message::ZombieFlicked;
void* LMMessageRouter::LuaZombieIceAgeChiefSpwanWind = (void*)&Message::ZombieIceAgeChiefSpwanWind;
void* LMMessageRouter::LuaZombieInOcean = (void*)&Message::ZombieInOcean;
void* LMMessageRouter::LuaZombieMowed = (void*)&Message::ZombieMowed;
void* LMMessageRouter::LuaZombiePinched = (void*)&Message::ZombiePinched;
void* LMMessageRouter::LuaZombiePlanted = (void*)&Message::ZombiePlanted;
void* LMMessageRouter::LuaZombieRiseFromGround = (void*)&Message::ZombieRiseFromGround;
void* LMMessageRouter::LuaZombieTossed = (void*)&Message::ZombieTossed;
void* LMMessageRouter::LuaZombieWarningEffectStarted = (void*)&Message::ZombieWarningEffectStarted;
void* LMMessageRouter::LuatakeFreezingWind = (void*)&Message::takeFreezingWind;
void* LMMessageRouter::LuatakeSpawnShield = (void*)&Message::takeSpawnShield;
void* LMMessageRouter::LuazombossMechTakeDamage = (void*)&Message::zombossMechTakeDamage;
