//
//  WorldMapActivityHome.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "AudioMgr.h"
#include "GameMaskUI.h"
#include "LawnApp.h"
#include "MapEventItem.h"
#include "GameCommon.h"
#include "GameEventMgr.h"
#include "UIHelper.h"
#include "UIWidget.h"
#include "WorldMap.h"
#include "ActivityManager.h"
#include "FestivalManager.h"
#include "GameStateMgr.h"
#include "LevelOfTheDay.h"
#include "PlayerInfo.h"
#include "ProfileMgr.h"
#include "TimeTravelSelEntranceUI.h"
#include "UILimitedGacha.h"
#include "UIRedPacket.h"
#include "WorldMapActivityHome.h"
#include "WorldMap_ActivityHomeButton.h"

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL("IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON("IMAGE_UI_HUD_WORLDMAP_NOTICE_ICON");

/////////////// Lifecycle ///////////////

WorldMapActivityHome::WorldMapActivityHome(int activityIndex)
{
	if (gLawnApp->CanLoadGroup("LUA_UI_Anniversary"))
	{
		gLawnApp->LoadGroup("LUA_UI_Anniversary");
	}
	if (gLawnApp->CanLoadGroup("UPDATE_UI_Anniversary"))
	{
		gLawnApp->LoadGroup("UPDATE_UI_Anniversary");
	}
	m_iBgWidth = 0;
	PrepareActivityConfig();
	FillState();
	InitView();
}

WorldMapActivityHome::~WorldMapActivityHome()
{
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

__attribute__((noclone, noinline)) static int UIScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

float WorldMapActivityHome::GetItemLeftMargin()
{
	return UIScaleNum(16);
}

float WorldMapActivityHome::GetItemHInterval()
{
	return UIScaleNum(16);
}

float WorldMapActivityHome::GetItemRightMargin()
{
	return UIScaleNum(16);
}

int WorldMapActivityHome::GetBaseHeight()
{
	Sexy::Image* image = IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL;
	return UIScaleNum(20) + image->mHeight;
}

int WorldMapActivityHome::GetPanelHeight()
{
	int count = m_btnMap.size();
	int baseHeight = GetBaseHeight();
	return baseHeight + (count - 1) / 5 * baseHeight;
}

int WorldMapActivityHome::GetItemCount()
{
	return static_cast<int>(m_activityOrderList.size());
}

UIWidget* WorldMapActivityHome::GetAssociatedMainWidget()
{
	return UIWidget::GetWidgetBySheetName("UIWorldMapActivityHomeButton");
}

/////////////// Setup ///////////////

void WorldMapActivityHome::PrepareActivityConfig()
{
	m_resNameMap.clear();
	m_resNameMap[HomeGachaActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_GACHA";
	m_resNameMap[HomeGiftBagActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_GACHA";
	m_resNameMap[HomePlantActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PLANT";
	m_resNameMap[HomeDrawDollActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_DRAW_DOLL";
	m_resNameMap[HomeDangerRoomActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_ENDLESS_CHALLENGE";
	m_resNameMap[HomeRedPacketActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_RED_PACKET";
	m_resNameMap[HomeSpringShopActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_SPRING_SHOP";
	m_resNameMap[HomeDinoCrisisActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_DINO_CRISIS";
	m_resNameMap[HomePlantTreeActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PLANTTREE";
	m_resNameMap[HomeChildrenDayActivity] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY";
	m_resNameMap[HomeChildrenDayActivity2018] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_CHILDRENDAY2018";
	m_resNameMap[HomeSummerEventActivity] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_SUMMSEREVENT";
	m_resNameMap[HomeTimeTravelActivity] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_TIMETRAVEL";
	m_resNameMap[HomeModernWechatActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_MODERN_WECHAT";
	m_resNameMap[HomeNationalHolidayActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NATIONAL_HOLIDAY";
	m_resNameMap[HomeMiniGameActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_MINI_GAME";
	m_resNameMap[HomeDaveClubActivity] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_DAVECLUB";
	m_resNameMap[HomeChrismasActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_CHRISMAS_EVENT";
	m_resNameMap[HomeFestivalActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_FESTIVAL_EVENT";
	m_resNameMap[HomePlantSpecialOfferActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PLANT_SPECIAL_OFFER";
	m_resNameMap[HomeActivity_NationalBundle] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PRERECHARGEAWARD";
	m_resNameMap[HomeActivity_Worldcup] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_WORLDCUP";
	m_resNameMap[HomeFestivalDragonBoatActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_DRAGONBOAT";
	m_resNameMap[HomeExpPlantActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_EXP_PLANT";
	m_resNameMap[HomeNationalDay2018Activity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NATIONAL_HOLIDAY";
	m_resNameMap[HomeActivity_Joust] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_JOUST";
	m_resNameMap[Home5thActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_5TH_EVENT";
	m_resNameMap[HomeActivity_WebGame] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_WEBGAME";
	m_resNameMap[HomeLimitLottery] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_LIMIT_LOTTERY";
	m_resNameMap[HomeActivity_DailySignActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_DAILY_SIGN";
	m_resNameMap[HomeActivity_NewYear_2018] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_NEWYEAR_2018";
	m_resNameMap[HomeBossActivity] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_BOSSCHALLENGE";
	m_resNameMap[HomeActivity_TravelLog] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_QUEST";
	m_resNameMap[HomeActivity_DaveTreasure] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_DAVETREASURE";
	m_resNameMap[HomeActivity_RechargeReward] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_RECHARGEREWARD";
	m_resNameMap[HomeActivity_HappyVaseBreaker] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_HAPPYVASEBREAKER";
	m_resNameMap[HomeActivity_PlantAdventure] = "IMAGE_UI_HUD_WORLDMAP_TINY_ICON_PLANT_ADVENTURE";
	m_resNameMap[HomeActivity_PennyGuide] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PENNYGUIDE";
	m_resNameMap[HomeActivity_AnniversaryTreasure] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_ANNIVERSARY_TREASURE";
	m_resNameMap[HomeActivity_MysteryStore] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_MYSTERY_STORE";
	m_resNameMap[HomeActivity_FightZodiac] = "IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_FIGHT_ZODIAC";
	m_resNameMap[HomeActivity_Levels] = "IMAGE_UI_HUD_WORLDMAP_BIG_ICON_CHALLENGE";

	m_activityOrderList.clear();
	m_activityOrderList.push_back(HomePlantTreeActivity);
	m_activityOrderList.push_back(HomeChildrenDayActivity);
	m_activityOrderList.push_back(HomeChildrenDayActivity2018);
	m_activityOrderList.push_back(HomeDangerRoomActivity);
	m_activityOrderList.push_back(HomeGachaActivity);
	m_activityOrderList.push_back(HomePlantActivity);
	m_activityOrderList.push_back(HomeRedPacketActivity);
	m_activityOrderList.push_back(HomeSpringShopActivity);
	m_activityOrderList.push_back(HomeDrawDollActivity);
	m_activityOrderList.push_back(HomeSummerEventActivity);
	m_activityOrderList.push_back(HomeTimeTravelActivity);
	m_activityOrderList.push_back(HomeModernWechatActivity);
	m_activityOrderList.push_back(HomeNationalHolidayActivity);
	m_activityOrderList.push_back(HomeMiniGameActivity);
	m_activityOrderList.push_back(HomeDaveClubActivity);
	m_activityOrderList.push_back(HomeChrismasActivity);
	m_activityOrderList.push_back(HomeFestivalActivity);
	m_activityOrderList.push_back(HomePlantSpecialOfferActivity);
	m_activityOrderList.push_back(HomeActivity_NationalBundle);
	m_activityOrderList.push_back(HomeActivity_Worldcup);
	m_activityOrderList.push_back(HomeFestivalDragonBoatActivity);
	m_activityOrderList.push_back(HomeExpPlantActivity);
	m_activityOrderList.push_back(HomeNationalDay2018Activity);
	m_activityOrderList.push_back(HomeActivity_Joust);
	m_activityOrderList.push_back(Home5thActivity);
	m_activityOrderList.push_back(HomeActivity_WebGame);
	m_activityOrderList.push_back(HomeLimitLottery);
	m_activityOrderList.push_back(HomeActivity_DailySignActivity);
	m_activityOrderList.push_back(HomeActivity_NewYear_2018);
	m_activityOrderList.push_back(HomeBossActivity);
	m_activityOrderList.push_back(HomeActivity_TravelLog);
	m_activityOrderList.push_back(HomeActivity_DaveTreasure);
	m_activityOrderList.push_back(HomeActivity_RechargeReward);
	m_activityOrderList.push_back(HomeActivity_HappyVaseBreaker);
	m_activityOrderList.push_back(HomeActivity_PlantAdventure);
	m_activityOrderList.push_back(HomeActivity_PennyGuide);
	m_activityOrderList.push_back(HomeActivity_AnniversaryTreasure);
	m_activityOrderList.push_back(HomeActivity_MysteryStore);
	m_activityOrderList.push_back(HomeActivity_FightZodiac);
	m_activityOrderList.push_back(HomeActivity_Levels);
}

/////////////// Layout ///////////////

void WorldMapActivityHome::InitView()
{
	if (LayoutItems() >= 0)
	{
		int offset = UIScaleNum(0);
		Resize(offset, offset, m_iBgWidth, m_iBgHeight);
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			Sexy::Point pos = widget->GetCenterPointOnScreen();
			Move(pos.mX, pos.mY + (UIScaleNum(20) + IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL->mHeight) * 0.5f - UIScaleNum(10));
		}
	}
}

/////////////// Draw ///////////////

void WorldMapActivityHome::Draw(Sexy::Graphics* i_g)
{
	int height = m_iBgHeight - UIScaleNum(20);
	Widget::Draw(i_g);
	Draw9SliceImage(i_g, Sexy::Rect(UIScaleNum(0), UIScaleNum(20), m_iBgWidth, height), IMAGE_UI_HUD_WORLDMAP_ACTIVITY_HOME_PANEL);
}

/////////////// Tutorial ///////////////

void WorldMapActivityHome::InitDangerRoomTutotrial()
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
			mask->SetDialogOffset(UIScaleNum(-250), UIScaleNum(-150));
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

void WorldMapActivityHome::InitJoustTutotrial()
{
	std::unordered_map<int, PVZ2UIButton*>::iterator button = m_btnMap.find(HomeActivity_Joust);
	PVZ2UIButton* btn = NULL;
	if (button != m_btnMap.end())
	{
		btn = button->second;
	}
	if (btn)
	{
		GameMaskUI* mask = GameMaskUI::ShowMask(btn, GameMaskUI::Arrow_Down, "");
		if (mask)
		{
			mask->SetDialogOffset(UIScaleNum(-250), UIScaleNum(-150));
		}
	}
	else
	{
		WorldMap* worldMap = gLawnApp->GetWorldMap();
		if (worldMap)
		{
			worldMap->CancelTutorial(TUTORIAL_JOUST);
		}
	}
}

/////////////// Events ///////////////

void WorldMapActivityHome::ButtonPress(int i_id)
{
	gAudioMgr->SendEvent("Play_UI_Button_Click_Press", NULL);
}

void WorldMapActivityHome::ButtonDepress(int i_id)
{
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	bool isTutorial = profile->GetActiveTutorial() == TUTORIAL_DANGERROOM_INTRO_2;
	if (isTutorial && i_id != HomeDangerRoomActivity)
	{
		return;
	}
	gAudioMgr->SendEvent("Play_UI_Button_Click_Release", NULL);
	switch (i_id)
	{
	case HomeBossActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_BossChallenge);
			}
		}
		break;
	}
	case HomeGachaActivity:
		UILimitedGacha::createWithNetwork();
		break;
	case HomeGiftBagActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_First_Recharge);
			}
		}
		break;
	}
	case HomePlantActivity:
		Cpp2Lua("OpenAnniversaryUI");
		break;
	case HomeDrawDollActivity:
		gLawnApp->ShowGeilivableLottery(true);
		break;
	case HomeDangerRoomActivity:
	{
		if (isTutorial)
		{
			gLawnApp->KillGameMaskUI();
		}
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_DangerRoom);
			}
		}
		break;
	}
	case HomeRedPacketActivity:
		UIRedPacket::create();
		break;
	case HomeSpringShopActivity:
		Cpp2Lua("OpenSpringShopUI");
		break;
	case HomeDinoCrisisActivity:
		Cpp2Lua("OpenDinosaurDanger");
		break;
	case HomePlantTreeActivity:
		Cpp2Lua("OpenPlantTreeMain");
		break;
	case HomeChildrenDayActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_ChildrenDay);
			}
		}
		break;
	}
	case HomeChildrenDayActivity2018:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_ChildrenDay2018);
			}
		}
		break;
	}
	case HomeSummerEventActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				Sexy::LazySingleton<LevelOfTheDaySystem>::GetInstance().setCurLotdAcType(LevelOfTheDay_SummerEvent);
				gLawnApp->ShowLevelofDayEntrance();
			}
		}
		break;
	}
	case HomeTimeTravelActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				Sexy::LazySingleton<LevelOfTheDaySystem>::GetInstance().setCurLotdAcType(LevelOfTheDay_TimeTravel);
				TimeTravelSelEntranceUI::ShowDialog();
			}
		}
		break;
	}
	case HomeModernWechatActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_WechatShare);
			}
		}
		break;
	}
	case HomeNationalHolidayActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_NationalHoliday);
			}
		}
		break;
	}
	case HomeMiniGameActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Festival_MiniGame_2019);
			}
		}
		break;
	}
	case HomeDaveClubActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_DaveClub);
			}
		}
		break;
	}
	case HomeChrismasActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Chrismas);
			}
		}
		break;
	}
	case HomeFestivalActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_RechargeWelfare);
			}
		}
		break;
	}
	case HomePlantSpecialOfferActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Plant_Special_Offer);
			}
		}
		break;
	}
	case HomeActivity_NationalBundle:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_NationalBundle);
			}
		}
		break;
	}
	case HomeActivity_Worldcup:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_worldCup);
			}
		}
		break;
	}
	case HomeFestivalDragonBoatActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_FestivalDragonBoat);
			}
		}
		break;
	}
	case HomeExpPlantActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_SpringDailyReward);
			}
		}
		break;
	}
	case HomeNationalDay2018Activity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_NationdayEntrance2018);
			}
		}
		break;
	}
	case HomeActivity_Joust:
	{
		UIWidget* widget = UIWidget::GetWidgetBySheetName("UIWorldMapStarConvertButton");
		if (widget)
		{
			widget->SetVisible(false);
		}
		gGameStateMgr->ShowJoustDashboardScreen();
		break;
	}
	case Home5thActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_5th);
			}
		}
		break;
	}
	case HomeActivity_WebGame:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Web_Game);
			}
		}
		break;
	}
	case HomeLimitLottery:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_LimitLottery);
			}
		}
		break;
	}
	case HomeActivity_DailySignActivity:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Daily_Sign_Activity);
			}
		}
		break;
	}
	case HomeActivity_NewYear_2018:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_NewYear_2018);
			}
		}
		break;
	}
	case HomeActivity_TravelLog:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_TravelLog);
			}
		}
		break;
	}
	case HomeActivity_DaveTreasure:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_DaveTreasure);
			}
		}
		break;
	}
	case HomeActivity_RechargeReward:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Spring_RechargeReward);
			}
		}
		break;
	}
	case HomeActivity_HappyVaseBreaker:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_HappyVaseBreaker);
			}
		}
		break;
	}
	case HomeActivity_PlantAdventure:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_PlantAdventure);
			}
		}
		break;
	}
	case HomeActivity_PennyGuide:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_PennyGuide);
			}
		}
		break;
	}
	case HomeActivity_AnniversaryTreasure:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_Anniversary_Treasure);
			}
		}
		break;
	}
	case HomeActivity_MysteryStore:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_MysteryStore);
			}
		}
		break;
	}
	case HomeActivity_FightZodiac:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				button->RequestData(Activity_FightZodiac);
			}
		}
		break;
	}
	case HomeActivity_Levels:
	{
		UIWidget* widget = GetAssociatedMainWidget();
		if (widget)
		{
			WorldMap_ActivityHomeButton* button = widget->Cast<WorldMap_ActivityHomeButton>();
			if (button)
			{
				Sexy::LazySingleton<FestivalManager>::GetInstance().FestivalInit();
				button->RequestData(Activity_Levels);
			}
		}
		break;
	}
	}
	gLawnApp->KillActivityHome();
	gMessageRouter->Post(Message::PopAllButtonsState);
}

void WorldMapActivityHome::OnOK()
{
	gLawnApp->KillPVZ2Dialog();
}

void WorldMapActivityHome::onCloseDialog()
{
	gLawnApp->KillPVZ2Dialog();
}
