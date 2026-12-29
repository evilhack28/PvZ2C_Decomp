//
//  WorldMapActivityHomeExtra.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-14.
//

#include "SexyAppFramework/Common.h"

#include "AudioMgr.h"
#include "GameMaskUI.h"
#include "LawnApp.h"
#include "MapEventItem.h"
#include "GameEventMgr.h"
#include "UIHelper.h"
#include "UIWidget.h"
#include "WorldMap.h"
#include "WorldMapActivityHomeExtra.h"

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL("IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON("IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON");

/////////////// Lifecycle ///////////////

WorldMapActivityHomeExtra::WorldMapActivityHomeExtra(int activityIndex)
{
	gLawnApp->LoadGroup("UI_World_Unlock_Pack");
	if (gLawnApp->CanLoadGroup("LUA_UI_Anniversary"))
	{
		gLawnApp->LoadGroup("LUA_UI_Anniversary");
	}
	if (gLawnApp->CanLoadGroup("UPDATE_UI_Anniversary"))
	{
		gLawnApp->LoadGroup("UPDATE_UI_Anniversary");
	}
	m_iBgWidth = 0;
	m_isRechargeBundle = false;
	m_isDangerRoomBundle = false;
	PrepareActivityConfig();
	FillState();
	InitView();
}

WorldMapActivityHomeExtra::~WorldMapActivityHomeExtra()
{
	gLawnApp->DeleteGroup("UI_World_Unlock_Pack");
	RemoveAllWidgets(true, false);
	m_btnMap.clear();
	if (gLawnApp->IsGroupLoadComplete("LUA_UI_Anniversary"))
	{
		gLawnApp->DeleteGroup("LUA_UI_Anniversary");
	}
	if (gLawnApp->IsGroupLoadComplete("UPDATE_UI_Anniversary"))
	{
		gLawnApp->DeleteGroup("UPDATE_UI_Anniversary");
	}
}

/////////////// Accessors ///////////////

float WorldMapActivityHomeExtra::GetItemLeftMargin()
{
	return UI_S(16);
}

float WorldMapActivityHomeExtra::GetItemHInterval()
{
	return UI_S(16);
}

float WorldMapActivityHomeExtra::GetItemRightMargin()
{
	return UI_S(16);
}

int WorldMapActivityHomeExtra::GetBaseHeight()
{
	Sexy::Image* image = IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL;
	return UI_S(20) + image->mHeight;
}

int WorldMapActivityHomeExtra::GetPanelHeight()
{
	int count = m_btnMap.size();
	int baseHeight = GetBaseHeight();
	int height = baseHeight + (count - 1) / 5 * baseHeight;
	if (m_isRechargeBundle || m_isDangerRoomBundle)
	{
		height += UI_S(25);
	}
	return height;
}

int WorldMapActivityHomeExtra::GetItemCount()
{
	return static_cast<int>(m_activityOrderList.size());
}

UIWidget* WorldMapActivityHomeExtra::GetAssociatedMainWidget()
{
	return UIWidget::GetWidgetBySheetName("UIWorldMapActivityHomeButtonExtra");
}

/////////////// Setup ///////////////

void WorldMapActivityHomeExtra::PrepareActivityConfig()
{
	m_resNameMap.clear();
	m_resNameMap[HomeGachaActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_GACHA";
	m_resNameMap[HomeAnniversary] = "LUA_IMAGE_UI_ANNIVERSARY_AND_ICON";
	m_resNameMap[HomePlantSpecialOfferActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PLANT_SPECIAL_OFFER";
	m_resNameMap[HomeWorldUnlockPack] = "IMAGE_UI_WORLD_UNLOCK_PACK_ICON_LIGHT";
	m_resNameMap[HomeRechargeBundle] = "IMAGE_UI_HUD_WORLDMAP_RECHARGE_BUNDLE";
	m_resNameMap[HomeActivity_LuckBag] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_LUCKBAG";
	m_resNameMap[HomeActivity_NewerPresent] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NEWER_PRESENT";
	m_resNameMap[HomeActivity_NewRecall] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NEWRECALL";
	m_resNameMap[HomeActivity_SecretStore] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_SECRET_STORE";
	m_resNameMap[HomeActivity_MonthlyCardSpecial] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_MONTHLY_CARD";

	m_activityOrderList.clear();
	m_activityOrderList.push_back(HomeGachaActivity);
	m_activityOrderList.push_back(HomeAnniversary);
	m_activityOrderList.push_back(HomePlantSpecialOfferActivity);
	m_activityOrderList.push_back(HomeWorldUnlockPack);
	m_activityOrderList.push_back(HomeRechargeBundle);
	m_activityOrderList.push_back(HomeActivity_LuckBag);
	m_activityOrderList.push_back(HomeActivity_NewerPresent);
	m_activityOrderList.push_back(HomeActivity_NewRecall);
	m_activityOrderList.push_back(HomeActivity_SecretStore);
	m_activityOrderList.push_back(HomeActivity_MonthlyCardSpecial);
}

/////////////// Layout ///////////////

void WorldMapActivityHomeExtra::InitView()
{
	if (LayoutItems() >= 0)
	{
		Resize(UI_S(0), UI_S(0), m_iBgWidth, m_iBgHeight);
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			Sexy::Point pos = widget->GetCenterPointOnScreen();
			Move(pos.mX + UI_S(60), pos.mY - (UI_S(20) + IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL->mHeight) * 0.5f - UI_S(10));
		}
	}
}

/////////////// Draw ///////////////

void WorldMapActivityHomeExtra::Draw(Sexy::Graphics* i_g)
{
	int height = m_iBgHeight - UI_S(20);
	Widget::Draw(i_g);
	Draw9SliceImage(i_g, Sexy::Rect(UI_S(0), UI_S(20), m_iBgWidth, height), IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL);
}

/////////////// Tutorial ///////////////

void WorldMapActivityHomeExtra::InitDangerRoomTutotrial()
{
	std::unordered_map<int, PVZ2UIButton*>::iterator button = m_btnMap.find(HomeDangerRoomActivity);
	PVZ2UIButton* btn = NULL;
	if (button != m_btnMap.end())
	{
		btn = button->second;
	}
	if (btn)
	{
		GameMaskUI* mask = GameMaskUI::ShowMask(btn, GameMaskUI::Arrow_Down, "[ADVICE_GOTO_DANGER_ROOM]");
		if (mask)
		{
			mask->SetDialogOffset(UI_S(-250), UI_S(-150));
		}
	}
	else
	{
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap)
		{
			worldMap->CancelTutorial(TUTORIAL_DANGERROOM_INTRO_2);
		}
	}
}

/////////////// Events ///////////////

void WorldMapActivityHomeExtra::ButtonPress(int i_id)
{
	gAudioMgr->SendEvent("Play_UI_Button_Click_Press", NULL);
}

void WorldMapActivityHomeExtra::OnOK()
{
	gLawnApp->KillPVZ2Dialog();
}

void WorldMapActivityHomeExtra::onCloseDialog()
{
	gLawnApp->KillPVZ2Dialog();
}
