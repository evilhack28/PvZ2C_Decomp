//
//  WorldMap_LevelofDay.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ActivityManager.h"
#include "AudioMgr.h"
#include "GameCommon.h"
#include "LawnApp.h"
#include "NetworkMgr.h"
#include "PlayerInfo.h"
#include "ProfileMgr.h"
#include "ReflectionBuilder.h"
#include "UIHelper.h"
#include "WorldMap_LevelofDay.h"

static int UIScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY("IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY_DOWN("IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY_DOWN");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON("IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON");

/////////////// Lifecycle ///////////////

WorldMap_LevelofDay::WorldMap_LevelofDay()
{
	gMessageRouter->Subscribe(Message::LevelofDayOpening, Sexy::MakeDelegate(*this, &WorldMap_LevelofDay::OnLevelofDayOpening));
	gMessageRouter->Subscribe(Message::WorldMapWorldLoaded, Sexy::MakeDelegate(*this, &WorldMap_LevelofDay::OnWorldLoaded));
}

WorldMap_LevelofDay::~WorldMap_LevelofDay()
{
	gMessageRouter->Unsubscribe(this);
}

void WorldMap_LevelofDay::initLoadingResourcesGroupList()
{
}

/////////////// Activation ///////////////

void WorldMap_LevelofDay::CheckActivated()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	SetVisible(profile && profile->GetLevelOfTheDayRemainDays(Activity_ChildrenDay2019) > 0 && profile->IsLevelOfTheDayInfoValid(Activity_ChildrenDay2019) && profile->IsLevelOfTheDayOpening(Activity_ChildrenDay2019));
}

void WorldMap_LevelofDay::OnLevelofDayOpening(bool i_success)
{
	if (i_success)
	{
		PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
		if (profile)
		{
			if (profile->GetLevelOfTheDayRemainDays(Activity_ChildrenDay2019) > 0 && profile->IsLevelOfTheDayInfoValid(Activity_ChildrenDay2019)
				&& profile->IsLevelOfTheDayOpening(Activity_ChildrenDay2019))
			{
				gLawnApp->ShowLevelofDayEntrance();
			}
			else
			{
				PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT]");
				dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog));
			}
		}
	}
	else
	{
		PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT]");
		dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog));
	}
}

void WorldMap_LevelofDay::OnWorldLoaded()
{
	CheckActivated();
}

void WorldMap_LevelofDay::onUpdate()
{
}

/////////////// Drawing ///////////////

void WorldMap_LevelofDay::Draw(Graphics* i_g)
{
	if (!IsVisible())
		return;

	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (!profile || profile->IsActiveServerConfigValid())
	{
		UIWidget::Draw(i_g);
		GraphicsAutoState autoState(i_g);
		translateToWidgetPosition(i_g);
		if (IsPressed())
		{
			i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY_DOWN, 0, 0);
		}
		else
		{
			i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY, 0, 0);

			bool hasChance = false;
			if (profile)
			{
				if (profile->IsLevelOfTheDayInfoValid(Activity_ChildrenDay2019) && profile->IsLevelOfTheDayOpening(Activity_ChildrenDay2019))
				{
					LevelofTheDayActiveInfo info = profile->GetLevelOfTheDayInfo(Activity_ChildrenDay2019);
					hasChance = info.currentDay < 8 && info.currentChance < 3;
				}
				hasChance = hasChance || profile->CanBuyChildrenDayItem();
			}
			if (hasChance)
				i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON, UIScaleNum(-15), 0);
		}
	}
}

/////////////// Input ///////////////

void WorldMap_LevelofDay::OnMouseUp(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, false);
}

void WorldMap_LevelofDay::OnMouseDown(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, true);
}

void WorldMap_LevelofDay::OnMouseMove(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, true);
}

void WorldMap_LevelofDay::updateButtonStates(const int i_mouseX, const int i_mouseY, const bool i_isPressed)
{
	if (IsMouseOver(i_mouseX, i_mouseY))
	{
		if (!IsPressed())
		{
			gAudioMgr->SendEvent("Play_UI_Map_Select_Universe_Press");
			SetIsPressed(i_isPressed);
		}
	}
	else
	{
		SetIsPressed(false);
	}

	if (!i_isPressed && IsMouseOver(i_mouseX, i_mouseY))
	{
		LawnApp* lawnApp = gLawnApp;
		if (lawnApp->IsLevelofDayEntranceValid())
		{
			lawnApp->KillLevelofDayEntrance();
			gMessageRouter->Post(Message::PopAllButtonsState);
		}
		else
		{
			OnButtonClicked();
		}
	}
}

void WorldMap_LevelofDay::OnButtonClicked()
{
	if (!gLawnApp->IsConnected())
		OnLevelofDayOpening(false);
	else
		NetworkMgr::Instance()->GetNewNetWorkProcess()->RequestActiveActivityStates(3);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap_LevelofDay);

void WorldMap_LevelofDay::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_LevelofDay);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(WorldMap_LevelofDay);
}
