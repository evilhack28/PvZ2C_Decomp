//
//  WorldMap_ScrollBarSpeaker.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "GameCommon.h"
#include "LawnApp.h"
#include "PrimeText_Game.h"
#include "ReflectionBuilder.h"
#include "UIHelper.h"
#include "WorldMap_ScrollBarSpeaker.h"

static int UIScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static float UIScaleNum(float i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_SPEAKER("IMAGE_UI_HUD_WORLDMAP_SPEAKER");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER("IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER");

/////////////// Lifecycle ///////////////

WorldMap_ScrollBarSpeaker::WorldMap_ScrollBarSpeaker()
{
	Reset();
}

WorldMap_ScrollBarSpeaker::~WorldMap_ScrollBarSpeaker()
{
}

void WorldMap_ScrollBarSpeaker::Reset()
{
	m_displayInfoCount = 0;
	m_textX = 0.0f;
	m_scrollSpeed = 0.0f;
	m_timeToDisplay = PVZ_EOT();
	m_textToScroll = L"";
	m_color = Color(Color::White);
	m_startScrollingText = false;
	m_textLength = 0;
	SetVisible(false);
}

/////////////// Scrolling ///////////////

void WorldMap_ScrollBarSpeaker::ScrollText(const SexyString& i_textToScroll, const Sexy::Color& i_color, int i_displayCount, float i_scrollSpeed, float i_durationToDelay)
{
	SetVisible(false);
	m_textToScroll = i_textToScroll;
	m_displayInfoCount = i_displayCount;
	m_scrollSpeed = i_scrollSpeed;
	m_timeToDisplay = PVZ_T() + i_durationToDelay;
	m_color = i_color;
	m_textLength = FONT_ALMANAC_STAT_NAME->SizeString_Line(m_textToScroll);
	m_startScrollingText = true;
	restartScrollingText();
}

void WorldMap_ScrollBarSpeaker::restartScrollingText()
{
	if (m_displayInfoCount > 0)
	{
		m_displayInfoCount--;
		m_textX = IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER->GetWidth();
	}
	else
	{
		Reset();
	}
}

bool WorldMap_ScrollBarSpeaker::doesCurScrollEnd() const
{
	return m_textX + m_textLength < IMAGE_UI_HUD_WORLDMAP_SPEAKER->GetWidth();
}

void WorldMap_ScrollBarSpeaker::onUpdate()
{
	if (m_startScrollingText && IsVisible())
	{
		m_textX -= UIScaleNum(PVZ_Dt() * m_scrollSpeed);
		if (doesCurScrollEnd())
		{
			restartScrollingText();
		}
	}

	if (m_timeToDisplay < PVZ_T())
	{
		SetVisible(true);
		m_timeToDisplay = PVZ_EOT();
	}
}

/////////////// Drawing ///////////////

void WorldMap_ScrollBarSpeaker::Draw(Graphics* i_g)
{
	SuperClass::Draw(i_g);
	if (m_startScrollingText)
	{
		GraphicsAutoState autoState(i_g);
		translateToWidgetPosition(i_g);
		i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER, 0, UIScaleNum(10));
		i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_SPEAKER, -IMAGE_UI_HUD_WORLDMAP_SPEAKER->GetWidth() * 0.5f, 0);
		i_g->SetClipRect(IMAGE_UI_HUD_WORLDMAP_SPEAKER->GetWidth() * 0.5f, 0,
			IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER->GetWidth() - IMAGE_UI_HUD_WORLDMAP_SPEAKER->GetWidth() * 0.5f,
			IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER->GetHeight());
		Rect textRect(m_textX, UIScaleNum(10.0f), m_textLength, IMAGE_UI_HUD_WORLDMAP_SCROLL_BAR_SPEAKER->GetHeight());
		WriteWordInRect(i_g, m_textToScroll, textRect, FONT_ALMANAC_STAT_NAME, m_color, DS_ALIGN_LEFT_VERTICAL_MIDDLE, false);
	}
}

/////////////// Reflection ///////////////


RT_CLASS_IMPLEMENT(WorldMap_ScrollBarSpeaker);

void WorldMap_ScrollBarSpeaker::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_ScrollBarSpeaker);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

		REFLECTION_CLASSBUILDER_FIELD(SexyString, m_textToScroll);
		REFLECTION_CLASSBUILDER_FIELD(Sexy::Color, m_color);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_startScrollingText);
	REFLECTION_CLASSBUILDER_END(WorldMap_ScrollBarSpeaker);
}

void WorldMap_ScrollBarSpeaker::initLoadingResourcesGroupList()
{
}
