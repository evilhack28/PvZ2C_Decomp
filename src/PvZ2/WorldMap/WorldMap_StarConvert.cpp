//
//  WorldMap_StarConvert.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "GameCommon.h"
#include "GameFeatureType.h"
#include "LawnApp.h"
#include "PlayerInfo.h"
#include "PrimeText_Game.h"
#include "ProfileMgr.h"
#include "ReflectionBuilder.h"
#include "UIEditor/StringHelper.h"
#include "UIHelper.h"
#include "WorldMap_StarConvert.h"

static int UIScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_STAR("IMAGE_UI_HUD_WORLDMAP_STAR");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_STAR_CONVERT_BUBBLE("IMAGE_UI_HUD_WORLDMAP_STAR_CONVERT_BUBBLE");

/////////////// Lifecycle ///////////////

WorldMap_StarConvert::WorldMap_StarConvert()
{
	SetImageNormal("IMAGE_UI_HUD_WORLDMAP_BIG_ICON_STAR_CONVERT");
	SetSoundPressed("Play_UI_Map_Select_Universe_Press");
	SetSoundReleased("Play_UI_Map_Select_Universe_Release");
	SetButtonAction([this]() { OnButtonClicked(); });

	m_canGet = false;
	m_convertObject.objectType = "";
	m_convertObject.objectName = "";
	m_convertObject.convertItems.clear();

	gMessageRouter->Subscribe(Message::WorldMapWorldLoaded, Sexy::MakeDelegate(*this, &WorldMap_StarConvert::OnRefreshStarConvert));
	gMessageRouter->Subscribe(Message::WorldMapLoadComplete, Sexy::MakeDelegate(*this, &WorldMap_StarConvert::OnRefreshStarConvert));
	gMessageRouter->Subscribe(Message::UniverseMapOpened, Sexy::MakeDelegate(*this, &WorldMap_StarConvert::OnRefreshStarConvert));
	gMessageRouter->Subscribe(Message::RefreshStarConvert, Sexy::MakeDelegate(*this, &WorldMap_StarConvert::OnRefreshStarConvert));
}

WorldMap_StarConvert::~WorldMap_StarConvert()
{
	gMessageRouter->Unsubscribe(this);

	m_convertObject.objectType = "";
	m_convertObject.objectName = "";
	m_convertObject.convertItems.clear();
}

/////////////// Activation ///////////////

void WorldMap_StarConvert::CheckActivated()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (profile)
	{
		m_stars = StrFormat(L"X%d", (int)profile->GetNumStars());
	}

	RefreshShouldDrawBubble();
	if (ShouldDrawBubble())
	{
		if ("Plant" == m_convertObject.objectType)
		{
			m_plantAnim.SafeRelease();
			SexyVector2 point(UIScaleNum(73), UIScaleNum(-10));
			m_plantAnim.InitPlantUIAnim(m_convertObject.objectName, 0.94f, point);
			if (m_plantAnim.IsValid())
			{
				m_plantAnim.HideAvatarLayer();
				m_plantAnim.PlayIdleLoop();
			}
		}
		else if ("Feature" == m_convertObject.objectType)
		{
			GameFeatureTypePtr featureType = GameFeatureType::GetGameFeatureTypeFromUnlockString(m_convertObject.objectName);
			m_featureImg = StringHelper::ToImage(featureType->UpgradeImage);
		}
	}

	SetVisible(true);
}

void WorldMap_StarConvert::OnRefreshStarConvert()
{
	if (IsVisible())
	{
		CheckActivated();
	}
}

void WorldMap_StarConvert::onUpdate()
{
	if ("Plant" == m_convertObject.objectType && m_plantAnim.IsValid())
	{
		m_plantAnim.OnUpdate();
	}
}

/////////////// Bubble ///////////////

bool WorldMap_StarConvert::ShouldDrawBubble()
{
	return !gLawnApp->IsStarConvertOpened() || m_canGet;
}

/////////////// Drawing ///////////////

void WorldMap_StarConvert::Draw(Graphics* i_g)
{
	if (!IsVisible())
		return;

	SetOnPressed(gLawnApp->IsStarConvertIValid());
	UIEasyButtonWidget::Draw(i_g);
	GraphicsAutoState autoState(i_g);
	translateToWidgetPosition(i_g);

	if (!IsPressed() && !GetIsOnPressed())
	{
		if (ShouldDrawBubble())
		{
			if ("" != m_convertObject.objectType && "" != m_convertObject.objectName)
			{
				i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_STAR_CONVERT_BUBBLE, UIScaleNum(40), UIScaleNum(-40));
				if ("Plant" == m_convertObject.objectType)
				{
					m_plantAnim.OnDraw(i_g);
				}
				else if ("Feature" == m_convertObject.objectType && m_featureImg)
				{
					i_g->DrawImage(m_featureImg, UIScaleNum(50), UIScaleNum(-55), m_featureImg->GetWidth() * 0.8, m_featureImg->GetHeight() * 0.8);
				}
			}
		}
	}

	i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_STAR, UIScaleNum(80), UIScaleNum(40));
	Sexy::Rect rect(UIScaleNum(85) + IMAGE_UI_HUD_WORLDMAP_STAR->GetWidth(), UIScaleNum(40), UIScaleNum(300), IMAGE_UI_HUD_WORLDMAP_STAR->GetHeight());
	WriteWordInRect(i_g, m_stars, rect, FONT_CREDITS_TITLE_ROLE_EN, Color(Color::White), DS_ALIGN_LEFT_VERTICAL_MIDDLE, true);
}

void WorldMap_StarConvert::OnButtonClicked()
{
	gLawnApp->ShowStarConvert();
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap_StarConvert);

void WorldMap_StarConvert::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_StarConvert);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIEasyButtonWidget);

	REFLECTION_CLASSBUILDER_END(WorldMap_StarConvert);
}
