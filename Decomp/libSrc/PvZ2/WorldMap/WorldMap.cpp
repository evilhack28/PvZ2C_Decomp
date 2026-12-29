//
//  WorldMap.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "WorldMap.h"
#include "WorldMapPropertySheet.h"
#include "ReflectionBuilder.h"
#include "WorldMap_EventBar.h"
#include "AnimationControllerHelpers.h"
#include "BusyAnimationManager.h"
#include "LawnApp.h"
#include "AudioMgr.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "WorldData.h"
#include "WorldMapCamera.h"
#include "UniverseMap.h"
#include "EffectAnimRig_ZombossHologram.h"
#include "GameStateMgr.h"
#include "WorldMap_LuaButtonsDelegate.h"
#include "UIWidget.h"
#include "PrimeText/PrimeText.h"
#include "ProfileUtils.h"
#include "MapPopupDialog.h"
#include "PurchaseBroker.h"
#include "GameEventMgr.h"
#include "RiftThemeMgr.h"
#include "PVZ2UnchartedModeNetworkMgr.h"
#include "WorldMapUtils.h"
#include "ZombieTreasureYeti.h"
#include "LevelOfTheDay.h"
#include "MapEventItem.h"
#include "SexyAppFramework/drivers/crashtracking/CrashTracking.h"
#include "CardGameUtils.h"
#include "PVZ2UnchartedModeUtils.h"
#include "EffectAnimRig_IslandNode.h"
#include "PlantAnimRig.h"
#include "EffectAnimRig_LevelNode.h"
#include "WorldMap_BackButton.h"
#include "RiftPlayerInfoBank.h"
#include "CoinBank.h"
#include "GemBank.h"
#include "PVZ1ModeNetworkMgr.h"
#include "TGALogMgr.h"
#include "TodLib/TodStringFile.h"
#include "GameCommon.h"
#include "PVZ2UIDialog.h"
#include "PVZ1ModeUtils.h"
#include "PVZDB.h"
#include "UIMetrics.h"
#include "GameStateMgr.h"

/////////////// Accessors ///////////////

bool WorldMap::IsYetiBadgeVisible()
{
	return false;
}

float WorldMap::GetSpeedFactorNodeReveal()
{
	return 1.0f;
}

void WorldMap::SetPreviousState(GameState state)
{
	m_previousState = state;
}

WorldMapActionManager& WorldMap::GetActionsMgr()
{
	return m_actionsMgr;
}

void WorldMap::SetAdviceText(SexyString i_text, MessageStyle i_messageStyle)
{
	m_showAdvice->SetLabel(i_text, i_messageStyle);
}

std::vector<MapPathGroup>& WorldMap::GetMapPathGroups()
{
	return m_mapPathGroups;
}

std::vector<PopAnimRig*>& WorldMap::GetPopAnimRigs()
{
	return m_popAnimRigs;
}

void WorldMap::SetMouseDownPos(const Sexy::Point& i_mousePoint)
{
	m_mouseDownPos = i_mousePoint;
}

const Sexy::Point& WorldMap::GetMouseDownPos()
{
	return m_mouseDownPos;
}

const Sexy::Point& WorldMap::GetStartingMouseDownPos()
{
	return m_startingMouseDownPos;
}

void WorldMap::SetBaseOffset(const Sexy::Point i_offset)
{
	m_baseOffset = i_offset;
}

bool WorldMap::IsActionQueued()
{
	return m_actionsMgr.Size() != 0;
}

PopAnimRig* WorldMap::GetPopAnimRigByID(const int16 i_popAnimID)
{
	return m_popAnimRigs[i_popAnimID];
}

bool WorldMap::IsInState(uint32 i_state) const
{
	return m_stateMachine.GetState() == i_state;
}

const bool WorldMap::IsUserInputEnabled()
{
	return m_tutorialScrollTimeStart == PVZ_EOT() && m_userInputEnabled;
}

const bool WorldMap::IsValidStateForInput()
{
	return m_tutorialScrollTimeStart == PVZ_EOT() && IsInState(WM_Ready);
}

bool WorldMap::IsLoaded()
{
	return getState() != WM_Loading && getState() != WM_BackgroundLoading;
}

SexyVector2 WorldMap::GetMapSpaceOffsetFromCameraCenter(float i_x, float i_y)
{
	FPoint aPos = m_camera->TransformPointFromCamera(mX + gLawnApp->mScreenBounds.mWidth / 2 + (int)m_cameraPosition.x, mY + gLawnApp->mScreenBounds.mHeight / 2 + (int)m_cameraPosition.y);
	float aCenterX = INV_S(aPos.mX);
	float aCenterY = INV_S(aPos.mY);
	return SexyVector2(i_x - aCenterX, i_y - aCenterY);
}

/////////////// Logic ///////////////

namespace RiftUtils { bool IsZombossUnlocked(); bool IsRiftTimedLevel(MapEventItem* i_event); const std::vector<int>& GetRiftTimedEventThemes(); time_t GetCurrentRiftEventTimeRemaining(); bool PlayerCanPlay(); void ShowLevelSetupScreen(MapEventItem* i_event, const Delegate1<const std::string&>& i_onPlayLevelCallback); }
namespace PlantWarsUtils { void ShowLevelSetupScreen(MapEventItem* i_event, const Delegate1<const std::string&>& i_onPlayLevelCallback); }

void WorldMap::onYetiSpawned()
{
}

void WorldMap::saveMapManifest()
{
}

void WorldMap::calculateCameraY()
{
}

void WorldMap::onNewVersionFound()
{
}

void WorldMap::onGoToEventButtonPressed()
{
}

void WorldMap::EditorEditCurrentMapEvent()
{
}

void WorldMap::EndWorldKeyRewardAnimation()
{
}

void WorldMap::EditorFinalizeEditCurrentMapEvent()
{
}

void WorldMap::onActivateStarGateAnimationFinished()
{
}

void WorldMap::onFinalizeStarGateAnimationFinished()
{
}

void WorldMap::queueQuestToastFeatureItemQuickStore()
{
}

void WorldMap::EditorMouseUp(const int i_mouseX, const int i_mouseY, const int i_clickCount)
{
}

void WorldMap::DrawEditorLabel(Graphics* i_g, const SexyString& i_labelText, const EditorInputArea& i_labelArea)
{
}

void WorldMap::EditorMouseDown(const int i_mouseX, const int i_mouseY, const int i_clickCount)
{
}

void WorldMap::EditorMouseMove(const int i_mouseX, const int i_mouseY)
{
}

void WorldMap::DrawEditorButton(Graphics* i_g, const Sexy::Rect& i_rect, const SexyString& i_label, const bool i_isDown)
{
}

void WorldMap::LoadSandboxLevel(const std::string i_levelname)
{
}

void WorldMap::EditorRemoveEvent(const MapEventItem* i_removeEvent, bool i_decoupleEvent)
{
}

void WorldMap::EditorRenameEvent(MapEventItem* i_event, const std::string& i_newName)
{
}

void WorldMap::EditorRenameWorld(WorldData* i_worldData, const std::string i_newWorldName)
{
}

void WorldMap::EditorRemoveEvents(std::vector<MapEventItem*> i_eventsToRemove, bool i_decoupleEvent)
{
}

void WorldMap::DrawEditorTextField(Graphics* i_g, const SexyString& i_labelText, const EditorInputArea& i_labelArea)
{
}

void WorldMap::EditorDecoupleEvent(const MapEventItem* i_removeEvent)
{
}

void WorldMap::EditorHandleDialogInput(const int i_mouseX, const int i_mouseY)
{
}

void WorldMap::EditorHandleMenuBarInput(const int i_mouseX, const int i_mouseY)
{
}

bool WorldMap::shouldPlayWorldKeyTutorial(PlayerInfo* i_playerInfo)
{
	return false;
}

void WorldMap::DoWorldMapPlantRewardDialog(PlantTypePtr i_awardedPlant)
{
}

void WorldMap::EditorSelectAllEventsInRect(const int& i_startX, const int& i_startY, const int& i_endX, const int& i_endY)
{
}

void WorldMap::StartWorldKeyRewardAnimation(ActionWorldKeyRewardAnimation* i_animationAction)
{
}

void WorldMap::testToClearUniverseTutorials(PlayerInfo* i_playerInfo)
{
}

MapEventItem* WorldMap::EditorGetAnyMapEventAtLocation(const int& i_mouseX, const int& i_mouseY)
{
	return NULL;
}

MapEventItem* WorldMap::EditorGetMapEventItemAtLocation(const int& i_mouseX, const int& i_mouseY, const MapEventType& i_eventType)
{
	return NULL;
}

bool WorldMap::shouldPlayUniverseIntroTutorial(PlayerInfo* i_playerInfo)
{
	return false;
}

MapEventItem* WorldMap::EditorGetAnyMapArtEventAtLocation(const int& i_mouseX, const int& i_mouseY)
{
	return NULL;
}

bool WorldMap::shouldPlayUnusableWorldKeyTutorial(PlayerInfo* i_playerInfo)
{
	return false;
}

MapEventItem* WorldMap::EditorGetAnyMapEventAtLocationOnAnyMap(const int& i_mouseX, const int& i_mouseY)
{
	return NULL;
}

void WorldMap::newMap(const std::string& i_worldName)
{
}

void WorldMap::KeyChar(SexyChar i_char)
{
}

void WorldMap::KeyDown(KeyCode i_key)
{
}

void WorldMap::saveMap(int i_filter)
{
}

void WorldMap::MouseMove(const int i_mouseX, const int i_mouseY)
{
}

void WorldMap::onExitState_Loading(WorldMapState i_toState)
{
}

void WorldMap::onExitState_Initializing(WorldMapState i_toState)
{
}

void WorldMap::onExitState_Ready(WorldMapState i_toState)
{
}

void WorldMap::onEnterState_WaitingToDie(WorldMapState i_fromState)
{
}

void WorldMap::onExitState_WaitingToDie(WorldMapState i_toState)
{
}

void WorldMap::onExitState_BackgroundInit(WorldMapState i_toState)
{
}

void WorldMap::initLoadingResourcesGroupList()
{
	initSpecialWorldResourcesGroupList();
}

void WorldMap::onEnterState_BackgroundLoading(WorldMapState i_fromState)
{
	StartLoad();
}

void WorldMap::PurgeWorldMapActions()
{
	m_actionsMgr.ClearActions();
}

void WorldMap::ForceTutorialToFinish()
{
	handleTutorialEnd(true);
}

void WorldMap::SwitchToLottery()
{
	QueueForTransition(GAME_Lottery);
}

void WorldMap::SwitchToLevelUp()
{
	QueueForTransition(GAME_LevelUp);
}

void WorldMap::SwitchToPlantAvatar()
{
	QueueForTransition(GAME_PlantAvatar);
}

void WorldMap::SwitchToPlantFamily()
{
	QueueForTransition(GAME_PlantFamily);
}

void WorldMap::SwitchToArtifact()
{
	QueueForTransition(GAME_ArtifactCultivation);
}

void WorldMap::SwitchToPlantGeneEnhancement()
{
	QueueForTransition(GAME_PlantGeneEnhancement);
}

void WorldMap::SwitchToNostalgiaPVZGameView()
{
	QueueForTransition(GAME_NostalgiaPVZ);
}

void WorldMap::SwitchToCustomLevelView()
{
	QueueForTransition(GAME_CustomLevel);
}

void WorldMap::OnPathDestinationAnimationFinished(const std::string& i_animName)
{
	m_mapPathDestinationOverlayRigOwner = NULL;
}

void WorldMap::onAdEnded(const std::string& i_placementOrigin, int i_coinsEarned, int i_videosWatched)
{
	m_waitingForAd = false;
}

void WorldMap::SetupUnchartedBirthdayEventBar()
{
	WorldMap_EventBar::SetBannerTypeOverride(WorldMap_EventBar::EVENT_BAR_UNCHARTED_BIRTHDAY);
}

void WorldMap::updateStateMachine()
{
	m_stateMachine.UpdateState();
}

void WorldMap::KillTutorialInput()
{
	m_tutorialRequiresEventInput = NULL;
	m_tutorialRequiresNavInput = false;
	m_tutorialRequiresPopupInput = false;
}

void WorldMap::PlayRandomZombossTaunts()
{
	m_zombossNextTauntTime = 1.0f;
}

void WorldMap::onEnterState_Ready(WorldMapState i_fromState)
{
	mVisible = true;
}

void WorldMap::cleanUpCurrentEditEvent()
{
	m_editorCurrentEditEvent.SetParentEventPtr(NULL);
}

void WorldMap::onAdBeginShowing()
{
	m_waitingForAd = true;
}

void WorldMap::ResetCameraVelocity()
{
	m_cameraVelocity.x = 0.0f;
	m_cameraVelocity.y = 0.0f;
}

void WorldMap::CalculateMinMaxZoomForWorld(WorldData* i_world)
{
	m_cameraZoomMax = 1.0f;
	m_cameraZoomMin = 1.0f;
}

bool WorldMap::isTutorialDeprecated(MapTutorialState i_tutorial)
{
	return i_tutorial >= TUTORIAL_ALMANAC_INTRO_1 && i_tutorial <= TUTORIAL_COUNT;
}

void WorldMap::onYetiFUEDialogYesButton()
{
	gLawnApp->KillPVZ2Dialog();
}

void WorldMap::onExitState_BackgroundLoading(WorldMapState i_toState)
{
	gLawnApp->m_busyManager->StopBusyIcon();
}

WorldMapState WorldMap::getState() const
{
	return m_stateMachine.GetState();
}

void WorldMap::QueueForTransition(const GameState i_gameState)
{
	if (!m_quitWhenResourcesLoad)
	{
		m_queuedGameState = i_gameState;
		m_quitWhenResourcesLoad = true;
	}
}

void WorldMap::onGateCancelButtonPressed()
{
	m_interactingEvent = NULL;
	if (m_tutorialRequiresPopupInput)
	{
		handleTutorialEnd();
	}
}

void WorldMap::OnUnlockAllLevels()
{
	updateMapEventsArt();
}

void WorldMap::onWorldMapShown()
{
	gAudioMgr->SendEvent("Play_World_Map_Events", NULL);
}

void WorldMap::onServerTimeReceived()
{
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	if (profile)
	{
		profile->RefreshEvent();
	}
}

bool WorldMap::CanBeClosed()
{
	if (!m_quitWhenResourcesLoad && !m_waitingForLevel && IsInState(WM_Ready))
	{
		return true;
	}
	return false;
}

void WorldMap::StopActions()
{
	WorldMap* worldMap = gLawnApp->GetWorldMap();
	if (worldMap)
	{
		worldMap->GetActionsMgr().StopActions();
	}
}

void WorldMap::DrawZombossHologram(Graphics* i_g, WorldMapCamera* i_camera, float i_posX, float i_posY)
{
	if (m_zombossHologramVisible)
	{
		i_camera->DrawPopAnimRig(m_zombossHologram, i_posX, i_posY, 1.0f, 1.0f, 0.0f);
	}
}

void WorldMap::cleanupZombossSoundRTPC()
{
	gAudioMgr->UnregisterForAudio(m_zombossSoundID);
}

void WorldMap::remapWorldMapEvents()
{
	WorldMapUtils::GetWorldDataForEdit()->RemapWorldMapEvents();
	prepEditedWorld();
}

void WorldMap::refreshMapPathGroups()
{
	rebuildMapPathGroups(GetCurrentWorld());
}

void WorldMap::onRiftOverAcknowledged()
{
	gLawnApp->KillPVZ2Dialog();
	gGameStateMgr->ShowRiftMap();
}

void WorldMap::SetupRiftEventBar()
{
	WorldMap_EventBar::GetBannerTypeOverride();
	WorldMap_EventBar::SetBannerTypeOverride(RiftUtils::IsZombossUnlocked() ? WorldMap_EventBar::EVENT_BAR_RIFT_ZOMBOSS_READY : WorldMap_EventBar::EVENT_BAR_RIFT);
}

void WorldMap::loadMap(const std::string& i_worldName)
{
	setupMap();
	gatherRequiredResourcesFromMapEvents();
}

void WorldMap::PlayZombossSound(const std::string& i_sampleName)
{
	gAudioMgr->SendEventThrottled(i_sampleName, 0.0f, m_zombossSoundID);
}

void WorldMap::QueueForLoadLevel(const std::string& i_levelName, const LevelSource i_levelSource)
{
	m_quitWhenResourcesLoad = true;
	m_queueLevelToLoad = i_levelName;
	m_queueLevelSource = i_levelSource;
}

void WorldMap::initializeToUniverseMap()
{
	m_universeMap->SetVisible(true);
	m_actionsMgr.SetRequiresInit(true);
}

void WorldMap::updateState_BackgroundInit()
{
	if (PVZ_T() >= m_stateEnterTime)
	{
		setState(WM_Ready);
	}
}

void WorldMap::setupMap()
{
	remapWorldMapEvents();
	initLoadedWorldResources();
	updateMapEventsArt();
}

void WorldMap::onEnterState_Loading(WorldMapState i_fromState)
{
	gLawnApp->m_busyManager->StartBusyIcon();
	gatherRequiredResourcesFromMapEvents();
	StartLoad();
}

void WorldMap::DoRewardUpgradeDialog(MapEventItem* i_event)
{
	if (m_tutorialRequiresEventInput)
	{
		m_tutorialRequiresEventInput = NULL;
		handleTutorialEnd();
	}
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	m_queuedMapPathEvent = i_event;
}

void WorldMap::PrepForLoading()
{
	if (getState() == WorldMapState_INVALID)
	{
		initLoadingResourcesGroupList();
		setState(WM_Loading);
	}
}

void WorldMap::setCurrentMapEventItem(MapEventItem* i_item)
{
	if (m_editorCurrentMapEventItem)
	{
		m_editorCurrentMapEventItem->m_isSelected = false;
	}
	m_editorCurrentMapEventItem = i_item;
	EditorClearSelectionGroup();
	if (m_editorCurrentMapEventItem)
	{
		m_editorCurrentMapEventItem->m_isSelected = true;
		m_editorSelectionGroup.push_back(m_editorCurrentMapEventItem);
	}
}

void WorldMap::EditorClearSelectionGroup()
{
	for (size_t i = 0; i < m_editorSelectionGroup.size(); i++)
	{
		m_editorSelectionGroup[i]->m_isSelected = false;
	}
	m_editorSelectionGroup.clear();
}

void WorldMap::TouchesCanceled()
{
	WorldMap_LuaButtonsDelegate::TouchesCanceled();
	m_currentTouchIdent = 0;
	UIWidget::ProcessedMouseUp(-100, -100, 0);
	if (m_zooming && m_zoomBounceStartTime == PVZ_EOT())
	{
		m_zoomBounceStartTime = PVZ_T();
		m_zoomBounceStartScale = m_cameraZoom;
	}
}

void WorldMap::onAppEnteredBackground()
{
	if (m_zooming || m_zoomBounceStartTime != PVZ_EOT())
	{
		m_zooming = true;
		m_zoomBounceStartTime = PVZ_T() - 0.2f;
		updateZoomBounce();
	}
}

void WorldMap::updateState_Loading()
{
	if (!hasRequiredResources())
	{
		gGameStateMgr->ShowLogoScreen();
		return;
	}
	if (checkLoadComplete())
	{
		CompleteLoad();
	}
}

void WorldMap::CenterOnMapEvent(const std::string& i_mapEventName, const bool i_preventScroll)
{
	if (i_mapEventName.empty())
	{
		return;
	}
	MapEventItem* mapEventItem = WorldMapUtils::GetWorldData()->FindEventByName(i_mapEventName);
	if (mapEventItem)
	{
		CenterOnMapEvent(mapEventItem, i_preventScroll);
		updateMapEventsArt();
	}
}

void WorldMap::RemovedFromManager(Sexy::WidgetManager* i_widgetManager)
{
	Widget::RemovedFromManager(i_widgetManager);
	if (m_universeMap)
	{
		gLawnApp->mWidgetManager->RemoveWidget(m_universeMap);
		gLawnApp->SafeDeleteWidget(m_universeMap);
		m_universeMap = NULL;
	}
}

void WorldMap::showZenGardenReminder(const SexyString& i_adviceText, const std::string& i_narrationEventId)
{
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	if (!profile->GetNarrationEventCompleted(i_narrationEventId))
	{
		profile->CompleteNarrationEvent(i_narrationEventId);
		m_showAdvice->SetLabel(i_adviceText, MESSAGE_STYLE_WORLDMAP_WINNI);
		m_tutorialTimeEnd = PVZ_T() + 5.0f;
	}
	m_tutorialState = TUTORIAL_NONE;
}

void WorldMap::TouchBegan(const Sexy::Touch& i_touch)
{
	WorldMap_LuaButtonsDelegate::TouchBegan(i_touch, mX, mY);
	if (!IsUserInputEnabled() || !IsValidStateForInput())
	{
		m_currentTouchIdent = 0;
		return;
	}
	if (m_currentTouchIdent == 0)
	{
		m_currentTouchIdent = i_touch.ident;
		handleTouchBegan(i_touch.location.mX, i_touch.location.mY);
	}
}

void WorldMap::SetStartingMouseDownPos(const Sexy::Point& i_mousePoint)
{
	m_startingMouseDownPos = i_mousePoint;
	m_mouseStationaryCount = 0;
	SetMouseDownPos(i_mousePoint);
	SetIsPressed(true);
	SetIsDragging(false);
	SetIsScrollLockedHorizontal(false);
	SetIsScrollLockedVertical(false);
}

void WorldMap::ZoomOutNoAnimation()
{
	ZoomOut();
	m_zooming = true;
	m_zoomBounceStartTime = PVZ_T() - 0.2f;
	updateZoomBounce();
	m_hasSavedStartLocation = false;
}

void WorldMap::PlacePathDestinationAnimationOnEvent(PopAnimRig* i_animation, MapEventItem* i_eventItem)
{
	if (m_mapPathDestinationOverlayRig)
	{
		delete m_mapPathDestinationOverlayRig;
	}
	m_mapPathDestinationOverlayRig = i_animation;
	m_mapPathDestinationOverlayRigOwner = i_eventItem;
}

void WorldMap::OnGesturePinch(Sexy::Point i_centerPoint, int i_distanceBetweenFingersSquared, float i_scaleDelta)
{
	if (!IsUserInputEnabled() || !IsValidStateForInput())
	{
		m_currentTouchIdent = 0;
	}
}

void WorldMap::onStartPVZ1Level(const std::string& i_levelName)
{
	Sexy::PrimeText::Instance()->ClearGlyphCache();
	gGameStateMgr->setCurrentLevelIsHardMode(false);
	SwitchToGameLevel(i_levelName, LEVELSOURCE_WorldMap, false);
}

void WorldMap::CancelTutorial(MapTutorialState i_tutorialName)
{
	m_tutorialState = TUTORIAL_NONE;
	ProfileUtils::Profile()->SetActiveTutorial(TUTORIAL_NONE);
	if (i_tutorialName == TUTORIAL_DANGERROOM_INTRO_2 || i_tutorialName == TUTORIAL_JOUST)
	{
		popUIState();
	}
}

void WorldMap::updateState_BackgroundLoading()
{
	StartLoad();
	if (checkLoadComplete())
	{
		CompleteLoad();
	}
	else
	{
		updateState_Ready();
	}
}

void WorldMap::onEnterState_BackgroundInit(WorldMapState i_fromState)
{
	initLoadedWorldResources();
	m_actionsMgr.QueueAllInitActions();
	if (Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile()->GetLastWorldMapZoomLevel() < 0.99f)
	{
		ZoomOutNoAnimation();
	}
}

void WorldMap::DrawPopanimRig(Graphics* i_g, WorldMapCamera* i_camera, const int16 i_popAnimID, float i_posX, float i_posY, float i_scaleX, float i_scaleY, float i_rotation)
{
	i_camera->DrawPopAnimRig(m_popAnimRigs[i_popAnimID], i_posX, i_posY, i_scaleX, i_scaleY, i_rotation);
}

void WorldMap::DrawWorldPopanimRig(Graphics* i_g, WorldMapCamera* i_camera, const int16 i_worldPopAnimID, WorldData* i_worldData, float i_posX, float i_posY, float i_scaleX, float i_scaleY, float i_rotation)
{
	i_camera->DrawPopAnimRig(i_worldData->m_worldPopAnimRigs[i_worldPopAnimID], i_posX, i_posY, i_scaleX, i_scaleY, i_rotation);
}

void WorldMap::DrawTransitionEffect(Graphics* i_g)
{
	if (m_fullScreenTransitionEffect)
	{
		const PopAnim* aPam = m_fullScreenTransitionEffect->GetPAM();
		SexyVector2 aSize(aPam->mAnimRect.mWidth, aPam->mAnimRect.mHeight);
		aSize = aSize * aPam->mDrawScale;
		SexyTransform2D aTransform;
		float aScale = std::max(1.0f, gLawnApp->mWidth / aSize.x);
		aTransform.Translate(-aSize.x * 0.5f, -aSize.y * 0.5f);
		aTransform.Scale(aScale, aScale);
		aTransform.Translate(gLawnApp->mWidth / 2, gLawnApp->mHeight / 2);
		m_fullScreenTransitionEffect->Draw(i_g, aTransform);
	}
}

void WorldMap::addToLoadingResourcesGroupList(const std::string& i_groupName)
{
	if (std::find(m_loadingResourcesList.begin(), m_loadingResourcesList.end(), i_groupName) == m_loadingResourcesList.end())
	{
		m_loadingResourcesList.push_back(i_groupName);
	}
}

void WorldMap::closeMapPopups()
{
	if (m_popupDialog->IsVisible())
	{
		Sexy::LazySingleton<ProfileMgr>::GetInstance().GetPurchaseBroker()->EndCartInstance();
	}
	m_popupDialog->PopOut();
	if (m_tutorialRequiresPopupInput)
	{
		handleTutorialEnd();
	}
}

void WorldMap::onContinueButtonPressed()
{
	gLawnApp->KillPVZ2Dialog();
	if (m_queuedMapPathEvent)
	{
		gMessageRouter->Broadcast(Message::WorldMapMapPathEnded);
		ActivateMapPathGroupWithEvent(m_queuedMapPathEvent, true);
		m_queuedMapPathEvent = NULL;
	}
}

void WorldMap::SetCameraBoundsToWorld(WorldData* i_world)
{
	float aLeft = S((float)i_world->m_boundingRect.mX);
	float aRight = S((float)i_world->m_boundingRect.mWidth);
	m_cameraBounds.mX = aLeft;
	m_cameraBounds.mWidth = aRight - gLawnApp->mScreenBounds.mWidth;
	m_cameraBounds.mY = 0;
	m_cameraBounds.mHeight = 0;
	CalculateMinMaxZoomForWorld(i_world);
}

void WorldMap::TouchEnded(const Sexy::Touch& i_touch)
{
	WorldMap_LuaButtonsDelegate::TouchEnded(i_touch, mX, mY);
	if (!IsUserInputEnabled() || !IsValidStateForInput())
	{
		m_currentTouchIdent = 0;
		return;
	}
	if (m_currentTouchIdent == i_touch.ident)
	{
		m_currentTouchIdent = 0;
		handleTouchEnded(i_touch.location.mX, i_touch.location.mY);
	}
}

void WorldMap::TouchMoved(const Sexy::Touch& i_touch)
{
	WorldMap_LuaButtonsDelegate::TouchMoved(i_touch, mX, mY);
	if (!IsUserInputEnabled() || !IsValidStateForInput())
	{
		m_currentTouchIdent = 0;
		return;
	}
	if (m_currentTouchIdent == 0 || m_currentTouchIdent == i_touch.ident)
	{
		handleTouchMoved(i_touch.location.mX, i_touch.location.mY);
	}
}

SexyVector2 WorldMap::getWorldCoordinateFromGrid(const float i_gridX, const float i_gridY)
{
	return SexyVector2(i_gridX * m_snapGridVectorX.x + i_gridY * m_snapGridVectorY.x, i_gridX * m_snapGridVectorX.y + i_gridY * m_snapGridVectorY.y);
}

void WorldMap::cleanupAudioRTPC(const MapEventItem* i_mapEventItem)
{
	if (i_mapEventItem->GetWorldPopanimID() != -1)
	{
		PopAnimRig* aRig = i_mapEventItem->GetWorldDataPtr()->m_worldPopAnimRigs[i_mapEventItem->GetWorldPopanimID()];
		if (aRig)
		{
			if (EffectAnimRig_IslandNode* aNode = aRig->Cast<EffectAnimRig_IslandNode>())
			{
				if (aNode->GetAudioID())
				{
					aNode->UnregisterAudioID();
				}
			}
			else if (PlantAnimRig* aPlant = aRig->Cast<PlantAnimRig>())
			{
			}
		}
	}
}

void WorldMap::EditorAppendToSelectionGroup(MapEventItem* i_event)
{
	for (size_t i = 0; i < m_editorSelectionGroup.size(); i++)
	{
		if (m_editorSelectionGroup[i] == i_event)
		{
			return;
		}
	}
	m_editorSelectionGroup.push_back(i_event);
	i_event->m_isSelected = true;
}

void WorldMap::doCardGameLevelPopup(MapEventItem* i_event)
{
	CardGameUtils::ShowLevelSetupScreen(i_event, Sexy::MakeDelegate(this, &WorldMap::onStartCardGameLevel));
	gAudioMgr->SendEvent("Play_UI_Rift_Node_Panel_Open");
}

void WorldMap::doPVZ2UnchartedLevelPopup(MapEventItem* i_event)
{
	PVZ2UnchartedModeUtils::ShowLevelSetupScreen(i_event, Sexy::MakeDelegate(this, &WorldMap::onStartPVZ2UnchartedModeLevel));
	gAudioMgr->SendEvent("Play_UI_Rift_Node_Panel_Open");
}

void WorldMap::doPlantWarsLevelPopup(MapEventItem* i_event)
{
	PlantWarsUtils::ShowLevelSetupScreen(i_event, Sexy::MakeDelegate(this, &WorldMap::onStartPlantWarsLevel));
	gAudioMgr->SendEvent("Play_UI_Rift_Node_Panel_Open");
}

void WorldMap::updateState_Initializing()
{
	if (UIWidget::IsLoadCompleteForAllWidgets() && (!m_universeMap || m_universeMap->IsLoaded()))
	{
		setupMap();
		gMessageRouter->Broadcast(Message::WorldMapLoadComplete);
		onFullyInitialized();
		gLawnApp->m_busyManager->StopBusyIcon();
		setState(WM_Ready);
	}
}

void WorldMap::ZoomIn(bool i_animate)
{
	FPoint aCenter(m_currentWorld->m_boundingRect.mX + m_currentWorld->m_boundingRect.mWidth / 2, m_currentWorld->m_boundingRect.mY + m_currentWorld->m_boundingRect.mHeight / 2);
	m_zoomBounceStartTime = PVZ_T();
	m_zoomBounceToMin = false;
	m_zoomBounceStartScale = m_cameraZoom;
	m_zoomBounceToMax = true;
	if (!m_hasSavedStartLocation)
	{
		m_zoomStartLocation = aCenter;
	}
}

std::string WorldMap::EditorGetEventNamePrefix(const MapEventType i_eventType)
{
	return "";
}

std::string WorldMap::EditorGetEventNamePrefix(const uint8 i_eventTypeID)
{
	return StrFormat("%s_%s_", Sexy::StringToLower(m_editorWorldData->m_worldName).c_str(), m_editorEventTypeNameList[i_eventTypeID].c_str());
}

void WorldMap::OnLoadingWorldAssets()
{
	if (m_currentWorld)
	{
		if (WorldMapUtils::IsRiftWorld(m_currentWorld->m_worldName))
		{
			if (!m_worldMapRiftEventBarInitialized)
			{
				SetupRiftEventBar();
				m_worldMapRiftEventBarInitialized = true;
			}
		}
		else if (PVZ2UnchartedModeUtils::IsUnchartedBirthday(m_currentWorld->m_worldName))
		{
			if (Sexy::LazySingleton<UnchartedModeNetworkMgr>::GetInstancePtr()->CheckAnniversaryBonus() && !m_worldMapRiftEventBarInitialized)
			{
				SetupUnchartedBirthdayEventBar();
				m_worldMapRiftEventBarInitialized = true;
			}
		}
	}
}

void WorldMap::onStartPlantWarsLevel(const std::string& i_levelName)
{
	CrashTracking::Log(StrFormat("WorldMap::onStartPlantWarsLevel - Starting level from pvz1mode dialog callback: %s", i_levelName.c_str()));
	Sexy::PrimeText::Instance()->ClearGlyphCache();
	gGameStateMgr->setCurrentLevelIsHardMode(false);
	SwitchToGameLevel(i_levelName, LEVELSOURCE_WorldMap, false);
}

void WorldMap::onYetiPlayLevelButtonPressed()
{
	if (TreasureYeti::IsSpawned())
	{
		PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
		CrashTracking::Log(StrFormat("[#43966] WorldMap::onYetiPlayLevelButtonPressed - Starting level from yeti play button: %s", profile->GetTreasureYetiLocation().c_str()));
		SwitchToGameLevel(profile->GetTreasureYetiLocation(), LEVELSOURCE_Yeti, false);
	}
}

void WorldMap::PlayLevelOfTheDay()
{
	std::string aLevelName;
	LevelOfTheDaySystem& aSystem = LevelOfTheDay::GetSystem();
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	if (aSystem.PickLevelNameForProfile(aLevelName, profile))
	{
		CrashTracking::Log(StrFormat("[#43966] WorldMap::PlayLevelOfTheDay - Starting level of the day from world map: %s", aLevelName.c_str()));
		SwitchToGameLevel(aLevelName, LEVELSOURCE_LevelOfTheDay, false);
	}
}

bool WorldMap::lastLevelCompletedIsMinibossEvent()
{
	std::string aLevelName = Sexy::StringToLower(gLawnApp->GetLastCompletedLevel());
	if ("" != aLevelName)
	{
		MapEventItem* aEvent = WorldMapUtils::GetWorldData()->FindEventByLevelName(aLevelName);
		if (aEvent)
		{
			return aEvent->GetLevelNodeType() == MINIBOSS_LEVEL;
		}
	}
	return false;
}

void WorldMap::UnloadResources()
{
	if (m_universeMap)
	{
		m_universeMap->UnloadResources();
	}
	if (!m_loadingResourcesList.empty())
	{
		gLawnApp->DeleteGroups(m_loadingResourcesList);
		m_loadingResourcesList.clear();
	}
	if (!m_loadedWorldResourcesList.empty())
	{
		int i = m_loadedWorldResourcesList.size();
		while (--i >= 0)
		{
			unloadFromLoadedWorldResourcesGroupList(m_loadedWorldResourcesList[i].WorldID);
		}
		m_loadedWorldResourcesList.clear();
	}
}

void WorldMap::onStartRiftLevel(const std::string& i_levelName)
{
	CrashTracking::Log(StrFormat("WorldMap::onStartRiftLevel - Starting level from rift dialog callback: %s", i_levelName.c_str()));
	Sexy::PrimeText::Instance()->ClearGlyphCache();
	gGameStateMgr->setCurrentLevelIsHardMode(false);
	MapEventItem* aEvent = WorldMapUtils::GetWorldData()->FindEventByLevelName(i_levelName);
	if (aEvent && RiftUtils::IsRiftTimedLevel(aEvent))
	{
		Sexy::LazySingleton<RiftThemeMgr>::GetInstance().SyncTheme(RiftUtils::GetRiftTimedEventThemes());
	}
	SwitchToGameLevel(i_levelName, LEVELSOURCE_WorldMap, false);
}

void WorldMap::onStartPVZ2UnchartedModeLevel(const std::string& i_levelName)
{
	if (PVZ2UnchartedModeUtils::GetUnchartedWorldType() == UnchartedWorldType_SpringFestival2024)
	{
		Sexy::LazySingleton<RiftThemeMgr>::GetInstance().SyncTheme(PVZ2UnchartedModeUtils::GetCurrentThemeList());
	}
	CrashTracking::Log(StrFormat("WorldMap::onStartPVZ2UnchartedModeLevel - Starting level from pvz1mode dialog callback: %s", i_levelName.c_str()));
	Sexy::PrimeText::Instance()->ClearGlyphCache();
	gGameStateMgr->setCurrentLevelIsHardMode(false);
	SwitchToGameLevel(i_levelName, LEVELSOURCE_WorldMap, false);
}

void WorldMap::SwitchToAlmanacFromPlantInfoPopup()
{
	ObjectTypeDescriptorPtr aObjectType = m_popupDialog->GetInfoObjectType();
	m_queuedAlmanacObject = aObjectType;
	QueueForTransition(GAME_Almanac);
	m_almanacOpenedFromPlantInfo = true;
	if (m_tutorialRequiresPopupInput)
	{
		handleTutorialEnd();
	}
}

Point WorldMap::snapWorldToGrid(const float i_worldX, const float i_worldY)
{
	Sexy::SimpleMatrix aMatrix(m_snapGridVectorX.x, m_snapGridVectorX.y, m_snapGridVectorY.x, m_snapGridVectorY.y, 0, 0);
	aMatrix.Invert();
	FPoint aPos = aMatrix.TransformPoint(FPoint(i_worldX, i_worldY));
	return Point((int)floorf(aPos.mX + 0.5f), (int)floorf(aPos.mY + 0.5f));
}

void WorldMap::cleanupAllAudioRTPCs()
{
	WorldDataManager* aManager = WorldMapUtils::GetWorldDataForEdit();
	for (int i = 0; i < aManager->GetWorldDataCount(); i++)
	{
		WorldData* aWorldData = aManager->GetWorldDataByIdx(i);
		if (aWorldData->m_worldResourcesData->ResGroupLoaded)
		{
			for (size_t j = 0; j < aWorldData->m_mapPieces.size(); j++)
			{
				cleanupAudioRTPC(&aWorldData->m_mapPieces[j]);
			}
			for (size_t j = 0; j < aWorldData->m_eventList.size(); j++)
			{
				cleanupAudioRTPC(&aWorldData->m_eventList[j]);
			}
		}
	}
}

void WorldMap::updateAllAudioRTPCs()
{
	if (m_currentWorld)
	{
		WorldDataManager* aManager = WorldMapUtils::GetWorldDataForEdit();
		for (int i = 0; i < aManager->GetWorldDataCount(); i++)
		{
			WorldData* aWorldData = aManager->GetWorldDataByIdx(i);
			if (aWorldData->m_worldResourcesData->ResGroupLoaded)
			{
				for (size_t j = 0; j < aWorldData->m_mapPieces.size(); j++)
				{
					updateAudioRTPC(&aWorldData->m_mapPieces[j]);
				}
				for (size_t j = 0; j < aWorldData->m_eventList.size(); j++)
				{
					updateAudioRTPC(&aWorldData->m_eventList[j]);
				}
			}
		}
	}
}

void WorldMap::prepEditedWorld()
{
	if (m_editorWorldData)
	{
		WorldDataManager* aManager = WorldMapUtils::GetWorldDataForEdit();
		for (int i = 0; i < aManager->GetWorldDataCount(); i++)
		{
			WorldData* aWorldData = aManager->GetWorldDataByIdx(i);
			bool aIsEdited = m_editorWorldData == aWorldData;
			for (size_t j = 0; j < aWorldData->m_mapPieces.size(); j++)
			{
				aWorldData->m_mapPieces[j].SetIsWorldBeingEdited(aIsEdited);
			}
			for (size_t j = 0; j < aWorldData->m_eventList.size(); j++)
			{
				aWorldData->m_eventList[j].SetIsWorldBeingEdited(aIsEdited);
			}
		}
	}
}

void WorldMap::recalculateCameraBounds()
{
	if (m_currentWorld)
	{
		SetCameraBoundsToWorld(m_currentWorld);
		m_camera->SetCameraCenter(m_cameraBounds.mX + (m_cameraBounds.mWidth + gLawnApp->mScreenBounds.mWidth) * 0.5f, m_cameraBounds.mY + (m_cameraBounds.mHeight + gLawnApp->mScreenBounds.mHeight) * 0.5f);
		CenterOnPoint(FPoint(m_currentWorld->m_boundingRect.mX + m_currentWorld->m_boundingRect.mWidth / 2, m_currentWorld->m_boundingRect.mY + m_currentWorld->m_boundingRect.mHeight / 2));
	}
}

void WorldMap::CenterOnPoint(const Sexy::FPoint i_centerPoint, const bool i_ignoreCameraBounds)
{
	FPoint aPos = m_camera->TransformPointToCamera(S(i_centerPoint.mX), S(i_centerPoint.mY));
	SetCameraPosition(mX + aPos.mX - gLawnApp->mScreenBounds.mWidth / 2, mY + aPos.mY - gLawnApp->mScreenBounds.mHeight / 2, i_ignoreCameraBounds);
	ResetCameraVelocity();
}

void WorldMap::ZoomOut()
{
	ResetCameraVelocity();
	m_zoomBounceStartTime = PVZ_T();
	m_zoomBounceStartScale = m_cameraZoom;
	FPoint aPos = m_camera->TransformPointFromCamera(gLawnApp->mScreenBounds.mWidth / 2 - mX + (int)m_cameraPosition.x, gLawnApp->mScreenBounds.mHeight / 2 - mY + (int)m_cameraPosition.y);
	FPoint aCenter((int)INV_S(aPos.mX), (int)INV_S(aPos.mY));
	m_zoomStartLocation = aCenter;
	m_zoomBounceToMax = false;
	m_hasSavedStartLocation = true;
	m_zoomBounceToMin = true;
}

bool WorldMap::CheckTutorialFinished(MapTutorialState i_tutorial)
{
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	switch (i_tutorial)
	{
	case TUTORIAL_MAP_INTRO_1:
		return profile->GetLevelCompleted("egypt2");
	case TUTORIAL_CONTINUE_EGYPT_3:
		return profile->GetLevelCompleted("egypt3");
	}
	return false;
}

void WorldMap::onFirstYetiSpawned()
{
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	std::string aName = "yeti_intro";
	profile->GetNarrationEventCompleted(StrFormat("nar_%s", aName.c_str()));
}

void WorldMap::popUIState()
{
	for (std::map<RtName, bool>::iterator it = m_pushedUIEnableState.begin(); it != m_pushedUIEnableState.end(); ++it)
	{
		UIWidget::GetWidgetBySheetName(WStringToString((*it).first.GetString()))->SetClickable((*it).second);
	}
	m_pushedUIEnableState.clear();
}

void WorldMap::purgeMapPathGroups()
{
	for (size_t i = 0; i < m_mapPathGroups.size(); i++)
	{
		for (size_t j = 0; j < m_mapPathGroups[i].Paths.size(); j++)
		{
			if (m_mapPathGroups[i].Paths[j].BeamAnimRig)
			{
				delete m_mapPathGroups[i].Paths[j].BeamAnimRig;
				m_mapPathGroups[i].Paths[j].BeamAnimRig = NULL;
			}
		}
	}
	m_mapPathGroups.clear();
}

void WorldMap::SetCameraPosition(float i_positionX, float i_positionY, const bool i_ignoreCameraBounds)
{
	if (i_ignoreCameraBounds)
	{
		m_cameraPosition.x = i_positionX;
		m_cameraPosition.y = i_positionY;
	}
	else
	{
		m_cameraPosition.x = std::max((float)m_cameraBounds.mX, std::min(i_positionX, (float)(m_cameraBounds.mX + m_cameraBounds.mWidth)));
		m_cameraPosition.y = std::max((float)m_cameraBounds.mY, std::min(i_positionY, (float)(m_cameraBounds.mY + m_cameraBounds.mHeight)));
	}
}

void WorldMap::SwitchToGameLevel(const std::string& i_levelName, const LevelSource i_levelSource, const bool i_useTimeTravel)
{
	if (CanBeClosed())
	{
		PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
		if (profile)
		{
			profile->SetWorldMapZoomData(m_cameraZoom, false);
		}
		if (i_useTimeTravel)
		{
			gGameStateMgr->QueueWarpTunnel();
		}
		else
		{
			gAudioMgr->SendEvent("Play_UI_Map_Select_Level", NULL);
		}
		gGameStateMgr->StartLevel(GetCurrentWorld()->m_worldName, i_levelName, -1, GAMETRANSITION_QuickWhite, GAMETRANSITION_QuickWhite, LEVELSOURCE_Arcade);
	}
	else
	{
		QueueForLoadLevel(i_levelName, i_levelSource);
	}
}

void WorldMap::SwitchToAlmanac()
{
	UIMetrics::BroadcastUIEvent("WorldMap", "Almanac");
	m_queuedAlmanacObject = gPlantTypeMgr->GetTypeFromTypeName("sunflower");
	QueueForTransition(GAME_Almanac);
}

WorldData* WorldMap::findBestWorldIntersection(const Rect& worldRect)
{
	WorldData* aBestData = NULL;
	float aBestArea = 0.0f;
	WorldDataManager* aManager = WorldMapUtils::GetWorldDataForEdit();
	for (int i = 0; i < aManager->GetWorldDataCount(); i++)
	{
		WorldData* aWorldData = aManager->GetWorldDataByIdx(i);
		if (aWorldData->m_boundingRect.Intersects(worldRect))
		{
			Rect aOverlap = aWorldData->m_boundingRect.Intersection(worldRect);
			float aArea = aOverlap.mWidth * aOverlap.mHeight;
			if (aArea > aBestArea)
			{
				aBestData = aWorldData;
				aBestArea = aArea;
			}
		}
	}
	return aBestData;
}

void WorldMap::updateState_WaitingToDie()
{
	if (!m_waitingForLevel)
	{
		UIWidget::UpdateUI();
	}
	WorldDataManager* aManager = WorldMapUtils::GetWorldDataForEdit();
	for (int i = 0; i < aManager->GetWorldDataCount(); i++)
	{
		WorldData* aWorldData = aManager->GetWorldDataByIdx(i);
		if (aWorldData->m_worldResourcesData->ResGroupLoaded)
		{
			for (size_t j = 0; j < aWorldData->m_worldPopAnimRigs.size(); j++)
			{
				aWorldData->m_worldPopAnimRigs[j]->UpdateAnim(PVZ_T(), PVZ_Dt());
			}
		}
	}
	for (size_t i = 0; i < m_popAnimRigs.size(); i++)
	{
		m_popAnimRigs[i]->UpdateAnim(PVZ_T(), PVZ_Dt());
	}
}

void WorldMap::pushUIStateAndDisableAll()
{
	m_pushedUIEnableState.clear();
	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_UIWIDGETS); it; ++it)
	{
		RtWeakPtr<UIWidget> aWidgetPtr = *it;
		UIWidget* aWidget = aWidgetPtr.GetObject()->Cast<UIWidget>();
		m_pushedUIEnableState[aWidget->GetPropertySheetPtrName()] = aWidget->IsClickable();
		aWidget->SetClickable(false);
	}
}

void WorldMap::SetMapPathAnimationState(MapPath* i_mapPath, const bool i_isUnlocked)
{
	if (i_isUnlocked)
	{
		i_mapPath->BeamAnimRig->PlayAndContinue("beam_path_open");
		i_mapPath->BeamAnimRig->SetCurrentFrameInAnimation(m_mapPathBeamOpen->GetCurrentFrameInAnimation());
	}
	else
	{
		i_mapPath->BeamAnimRig->PlayAndContinue("beam_path_on");
		i_mapPath->BeamAnimRig->RandomizeCurrentAnimFrame();
	}
}

void WorldMap::unloadFromLoadedWorldResourcesGroupList(int i_worldID)
{
	for (size_t i = 0; i < m_loadedWorldResourcesList.size(); i++)
	{
		if (m_loadedWorldResourcesList[i].WorldID == i_worldID)
		{
			gLawnApp->DeleteGroups(m_loadedWorldResourcesList[i].Resources);
			m_loadedWorldResourcesList.erase(m_loadedWorldResourcesList.begin() + i);
			WorldData* aWorldData = WorldMapUtils::GetWorldDataForEdit()->GetWorldDataByIndexInMapList(i_worldID);
			aWorldData->DeletePopAnimRigData();
			aWorldData->m_worldResourcesData->ResGroupLoaded = false;
			aWorldData->m_worldArtPieces.clear();
			break;
		}
	}
}

void WorldMap::updateMapPaths()
{
	bool aActive = false;
	for (size_t i = 0; i < m_mapPathGroups.size(); i++)
	{
		for (size_t j = 0; j < m_mapPathGroups[i].Paths.size(); j++)
		{
			MapPath& aPath = m_mapPathGroups[i].Paths[j];
			aPath.BeamAnimRig->UpdateAnim(PVZ_T(), PVZ_Dt());
			if (aPath.PathIsActive)
			{
				aActive = true;
				if (PVZ_T() >= aPath.PathRevealEndTime)
				{
					aActive = false;
					aPath.PathIsActive = false;
					MapEventItem* aEvent = aPath.DestinationEvent;
					SetMapPathAnimationState(&aPath, aEvent->IsUnlocked());
					aEvent->OnPrecedingPathRevealComplete(*this);
				}
			}
		}
	}
	if (aActive && !m_mapPathActive)
	{
		gAudioMgr->SendEvent("Play_UI_Map_LightBeam_Loop", NULL);
	}
	else if (!aActive && m_mapPathActive)
	{
		gAudioMgr->SendEvent("Play_UI_Map_LightBeam_Stop", NULL);
	}
	m_mapPathActive = aActive;
}

bool WorldMap::hasRequiredResources()
{
	for (size_t i = 0; i < m_loadingResourcesList.size();)
	{
		if (!gLawnApp->mResourceManager->GetResourceGroupNamed(m_loadingResourcesList[i++].c_str()))
		{
			return false;
		}
	}
	for (size_t i = 0; i < m_loadedWorldResourcesList.size(); i++)
	{
		WorldResourceLoadState& aState = m_loadedWorldResourcesList[i];
		for (size_t j = 0; j < aState.Resources.size();)
		{
			if (!gLawnApp->mResourceManager->GetResourceGroupNamed(aState.Resources[j++].c_str()))
			{
				return false;
			}
		}
	}
	return true;
}

void WorldMap::doPVZ1LevelPopup(MapEventItem* i_event)
{
	if (!PVZ1ModeUtils::PlayerCanPlay())
	{
		PVZ2UIDialog* aDialog = gLawnApp->ShowPVZ2Dialog(L"", L"[RIFT_SEASON_END_TIP]");
		aDialog->AddButton(L"[BUTTON_OK]", Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog), PVZ2UIDialog::BUTTON_TYPE_GENERIC_SECONDARY);
	}
	else
	{
		PVZ1ModeUtils::ShowLevelSetupScreen(i_event, Sexy::MakeDelegate(this, &WorldMap::onStartPVZ1ModeLevel));
		gAudioMgr->SendEvent("Play_UI_Rift_Node_Panel_Open", NULL);
	}
}

void WorldMap::doRiftLevelPopup(MapEventItem* i_event)
{
	if (RiftUtils::GetCurrentRiftEventTimeRemaining() <= 0)
	{
		showRiftOverNotice();
	}
	else if (!RiftUtils::PlayerCanPlay())
	{
		PVZ2UIDialog* aDialog = gLawnApp->ShowPVZ2Dialog(L"", L"[RIFT_SEASON_END_TIP]");
		aDialog->AddButton(L"[BUTTON_OK]", Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog), PVZ2UIDialog::BUTTON_TYPE_GENERIC_SECONDARY);
	}
	else
	{
		RiftUtils::ShowLevelSetupScreen(i_event, Sexy::MakeDelegate(this, &WorldMap::onStartRiftLevel));
		gAudioMgr->SendEvent("Play_UI_Rift_Node_Panel_Open", NULL);
	}
}

void WorldMap::showRiftOverNotice()
{
	PVZ2UIDialog* aDialog = gLawnApp->ShowPVZ2Dialog(S(490), S(280));
	aDialog->SetHeaderLabel(LANG_TRANS_SEXY_STRING("[RIFT_OVER_HEADER]"));
	aDialog->SetFooterLabel(L"[RIFT_OVER_DESCRIPTION]");
	aDialog->SetBackgroundDarken(true);
	aDialog->AddButton(L"[BUTTON_OK]", Sexy::MakeDelegate(*this, &WorldMap::onRiftOverAcknowledged));
	gAudioMgr->SendEvent("Play_UI_Menu_PopUp_General", NULL);
}

void WorldMap::onStartPVZ1ModeLevel(const std::string& i_levelName)
{
	CrashTracking::Log(StrFormat("WorldMap::onStartPVZ1ModeLevel - Starting level from pvz1mode dialog callback: %s", i_levelName.c_str()));
	Sexy::PrimeText::Instance()->ClearGlyphCache();
	gGameStateMgr->setCurrentLevelIsHardMode(false);
	if (PVZ1ModeUtils::IsHardMode())
	{
		Sexy::LazySingleton<RiftThemeMgr>::GetInstance().SyncTheme(PVZ1ModeUtils::GetCurrentThemeList());
	}
	SwitchToGameLevel(i_levelName, LEVELSOURCE_WorldMap, false);
	TGAPVZ1ModeData aData;
	aData._step = DString(3).c_str();
	aData._level = Sexy::LazySingleton<PVZ1ModeNetworkMgr>::GetInstancePtr()->GetCurrentLevel();
	aData._difficulty = PVZ1ModeUtils::IsHardMode() ? "1" : "0";
	Sexy::LazySingleton<TGALogMgr>::GetInstance().LogPVZ1Mode(aData);
}

void WorldMap::setupMapUI()
{
	CoinBank* aCoinBank = UIWidget::GetWidgetBySheetName("UIWorldMapCoinBank")->Cast<CoinBank>();
	bool isPVZ1World = m_currentWorld && WorldMapUtils::IsPVZ1World(m_currentWorld->m_worldName);
	bool isUnchartedWorld = m_currentWorld && WorldMapUtils::IsUnchartedWorld(m_currentWorld->m_worldName);
	bool isCardGameWorld = m_currentWorld && WorldMapUtils::IsCardGameWorld(m_currentWorld->m_worldName);
	bool isPlantWarsWorld = m_currentWorld && WorldMapUtils::IsPlantWarsWorld(m_currentWorld->m_worldName);
	bool aVisible = !isPVZ1World && !isUnchartedWorld && !isCardGameWorld && !isPlantWarsWorld;
	if (aCoinBank)
	{
		aCoinBank->SetVisible(aVisible);
	}
	GemBank* aGemBank = UIWidget::GetWidgetBySheetName("UIWorldMapGemBank")->Cast<GemBank>();
	if (aGemBank)
	{
		aGemBank->SetVisible(aVisible);
	}
}

void WorldMap::DoSharedHUDWidgetCreation(std::string i_metricsUILocation)
{
	WorldMap_BackButton* aBackButton = UIWidget::CreateWidget(L"UIWorldMapBackButton")->Cast<WorldMap_BackButton>();
	if (aBackButton)
	{
		aBackButton->SetVisible(false);
	}
	CoinBank* aCoinBank = UIWidget::CreateWidget(L"UIWorldMapCoinBank")->Cast<CoinBank>();
	if (aCoinBank)
	{
		aCoinBank->SetVisible(true);
		aCoinBank->SetIgnoreParentVisibility(true);
	}
	GemBank* aGemBank = UIWidget::CreateWidget(L"UIWorldMapGemBank")->Cast<GemBank>();
	if (aGemBank)
	{
		aGemBank->SetIgnoreParentVisibility(true);
		aGemBank->SetVisible(true);
	}
}

void WorldMap::setRiftPlayerBank()
{
	RiftPlayerInfoBank* aBank = UIWidget::CreateWidget(L"UIRiftPlayerInfoBank")->Cast<RiftPlayerInfoBank>();
	if (aBank)
	{
		aBank->SetVisible(true);
	}
}

void WorldMap::onLevelNodeClearedAnimFinished(const std::string& i_animName)
{
	if (!gLawnApp->GetLastCompletedLevel().empty())
	{
		gMessageRouter->Broadcast(Message::WorldMapMapPathEnded);
		MapEventItem* aEvent = WorldMapUtils::GetWorldDataForEdit()->FindEventByLevelName(gLawnApp->GetLastCompletedLevel());
		if (aEvent->GetPopanimID() != -1)
		{
			m_popAnimRigs[aEvent->GetPopanimID()]->Cast<EffectAnimRig_LevelNode>()->PlayCompletedAnimation();
		}
		gLawnApp->SetLastCompletedLevel("");
		if (!m_suppressNodeUnlockCascading)
		{
			ActivateMapPathGroupWithEvent(aEvent, true);
		}
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap);
