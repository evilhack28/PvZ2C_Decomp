//
//  WorldMapEventAlert.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-14.
//

#include "SexyAppFramework/Common.h"

#include "AudioMgr.h"
#include "LawnApp.h"
#include "PlayerInfo.h"
#include "PopAnimRig.h"
#include "PrimeText_Game.h"
#include "ProfileMgr.h"
#include "UIHelper.h"
#include "UniverseMap.h"
#include "WorldMap.h"
#include "WorldMapCamera.h"
#include "WorldMapEventAlert.h"
#include "GameCommon.h"

/////////////// Lifecycle ///////////////

WorldMapEventAlert::WorldMapEventAlert()
{
	m_alertState = WMEAS_BADGE;
	m_alertType = WMEA_DIALOG_YETI_LEVEL;
	SetDialogType(PD_DIALOG_OTHER);
	m_badgeAnimRig = NULL;
	m_event = NULL;
	m_visible = false;
	m_anchorType = PD_ANCHOR_FORCE_TOP;
	m_scrollOffset = 0;
	m_scrollWidget = NULL;
	m_needBuyYeti = false;
	m_yetiCoin = 0;
}

WorldMapEventAlert::~WorldMapEventAlert()
{
	if (m_badgeAnimRig)
	{
		delete m_badgeAnimRig;
		m_badgeAnimRig = NULL;
	}
}

/////////////// Accessors ///////////////

void WorldMapEventAlert::SetAnchorLocation(const Point i_location)
{
	MapPopupDialog::SetAnchorLocation(i_location);
	m_origAnchorLocation = m_anchorLocation;
}

void WorldMapEventAlert::SetPoppedInAnchorLocation(const Point i_location)
{
	m_origAnchorLocation = m_anchorLocation;
	m_anchorLocation = i_location;
}

bool WorldMapEventAlert::IsVisibleInBounds(Rect i_bounds)
{
	return Rect(m_location.mX, m_location.mY, m_width, m_height).Intersects(i_bounds);
}

/////////////// Logic ///////////////

__attribute__((noclone, noinline)) static int UIScaleNum(int i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static CachedResourcePtr<PopAnim> POPANIM_WORLDMAP_YETI_ICON("POPANIM_WORLDMAP_YETI_ICON");

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_PURPLEBUTTON_DOWN("IMAGE_UI_GENERIC_PURPLEBUTTON_DOWN");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_PURPLEBUTTON("IMAGE_UI_GENERIC_PURPLEBUTTON");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_YATI_HEAD("IMAGE_UI_HUD_WORLDMAP_YATI_HEAD");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_DIALOG_ASSET_COIN("IMAGE_UI_DIALOG_ASSET_COIN");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER("IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER");

void WorldMapEventAlert::PopOut()
{
	if (m_alertState == WMEAS_DIALOG)
	{
		setState(WMEAS_BADGE);
		m_anchorLocation = m_origAnchorLocation;
		calculateLocation();
	}
}

void WorldMapEventAlert::ShowBadge()
{
	setState(WMEAS_BADGE);
	m_visible = true;
}

void WorldMapEventAlert::HideBadge()
{
	m_visible = false;
}

void WorldMapEventAlert::Update()
{
	if (m_badgeAnimRig)
	{
		m_badgeAnimRig->UpdateAnim(PVZ_T(), PVZ_Dt());
	}
}

void WorldMapEventAlert::setState(AlertState i_state)
{
	m_alertState = i_state;
	switch (m_alertState)
	{
	case WMEAS_BADGE:
		setupBadgeState();
		break;
	case WMEAS_DIALOG:
		setupDialogState();
		break;
	}
	calculateLocation();
}

void WorldMapEventAlert::drawDialog(Sexy::Graphics* i_g)
{
	switch (m_alertType)
	{
	case WMEA_DIALOG_OTHER_WORLD:
		drawOtherWorldDialog(i_g);
		break;
	case WMEA_DIALOG_YETI_LEVEL:
		drawYetiLevelDialog(i_g);
		break;
	}
}

void WorldMapEventAlert::calculateBadgeLocation()
{
	const int x = m_anchorLocation.mX;
	const int y = m_anchorLocation.mY;
	m_location.mX = x - m_width * 0.5f;
	m_location.mY = y - m_height - S(14);
	m_caretPosition.mX = x;
	m_caretPosition.mY = y;
}

void WorldMapEventAlert::calculateLocation()
{
	if (m_alertType == WMEA_DIALOG_YETI_LEVEL)
	{
		m_boundingRect = gLawnApp->GetWorldMap()->GetWorldBoundingRect();
	}

	if (m_alertState == WMEAS_BADGE)
	{
		calculateBadgeLocation();
	}
	else
	{
		MapPopupDialog::calculateLocation();
	}
}

void WorldMapEventAlert::PopIn()
{
	if (m_alertState == WMEAS_BADGE)
	{
		if (m_alertType == WMEA_DIALOG_YETI_LEVEL)
		{
			if (!gLawnApp->GetWorldMap()->GetWorldBoundingRect().Contains(m_anchorLocation))
			{
				return;
			}
		}

		setState(WMEAS_DIALOG);
		calculateLocation();
	}
}

void WorldMapEventAlert::OnMouseUp(const int i_mouseX, const int i_mouseY)
{
	if (m_okayButton->mVisible && m_okayButton->Contains(i_mouseX, i_mouseY))
	{
		if (!m_okayAudioRelease.empty())
		{
			gAudioMgr->SendEvent(m_okayAudioRelease);
		}
		PopOut();
		m_onConfirmButtonPressed();
	}
	else if (m_alertState != WMEAS_DIALOG)
	{
		PopIn();
	}
}

void WorldMapEventAlert::Draw(Graphics* i_g)
{
	if (!m_visible || gLawnApp->GetWorldMap()->GetUniverseMap()->IsTransitioning())
	{
		return;
	}

	if (m_scrollWidget && m_scrollWidget->mX != m_scrollOffset)
	{
		const int offset = m_scrollWidget->mX - m_scrollOffset;
		m_scrollOffset = m_scrollWidget->mX;
		SetAnchorLocation(Point(m_anchorLocation.mX + offset, m_anchorLocation.mY));
		calculateLocation();
	}

	if (m_alertState != WMEAS_BADGE)
	{
		MapPopupDialog::Draw(i_g);
	}

	switch (m_alertState)
	{
	case WMEAS_BADGE:
	{
		const float transX = i_g->mTransX;
		const float transY = i_g->mTransY;
		const Point anchor = GetAnchorLocation();
		i_g->mTransX = anchor.mX;
		i_g->mTransY = anchor.mY;
		m_badgeAnimRig->Draw(i_g);
		i_g->mTransX = transX;
		i_g->mTransY = transY;
		break;
	}
	case WMEAS_DIALOG:
		drawDialog(i_g);
		break;
	}
}

void WorldMapEventAlert::DrawFromMap(Graphics* i_g, WorldMapCamera* i_camera, int index)
{
	if (!m_visible)
	{
		return;
	}

	if (m_alertState == WMEAS_BADGE && m_alertType == WMEA_DIALOG_YETI_LEVEL)
	{
		if (i_camera)
		{
			const Point anchor = GetAnchorLocation();
			i_camera->DrawPopAnimRig(m_badgeAnimRig, anchor.mX, anchor.mY, 0.0f, 1.0f, 0.0f);
		}
	}
	else
	{
		Draw(i_g);
	}
}

void WorldMapEventAlert::setupBadgeState()
{
	if (!m_badgeAnimRig)
	{
		RtWeakPtr<PopAnim> resource = POPANIM_WORLDMAP_YETI_ICON;
		PopAnim* pam = resource;
		pam->mDrawScale = gLawnApp->m_contentResolutionHeight * (1.0f / 1536.0f);
		m_badgeAnimRig = PopAnimRig::CreateRigOutsideTable(pam, PopAnimRig::StaticGetClass());
	}

	switch (m_alertType)
	{
	case WMEA_DIALOG_OTHER_WORLD:
	{
		m_badgeAnimRig->Play("yeti_world_icon", PLAY_CONTINUOUS);
		m_width = S(54);
		m_height = S(70);
		SexyTransform2D transform;
		transform.Translate(S(-97.0f), S(-125.0f));
		m_badgeAnimRig->SetRenderTransform(transform);
		break;
	}
	case WMEA_DIALOG_YETI_LEVEL:
	{
		m_badgeAnimRig->Play("yeti_map_icon", PLAY_CONTINUOUS);
		m_width = S(97);
		m_height = S(97);
		SexyTransform2D transform;
		transform.Translate(S(-97.0f), S(-122.0f));
		m_badgeAnimRig->SetRenderTransform(transform);
		break;
	}
	}

	m_badgeAnimRig->UpdateAnim(PVZ_T(), PVZ_Dt());
	m_okayButton->SetVisible(false);
	m_previewButton->SetVisible(false);
	m_closeButton->SetVisible(false);
}

void WorldMapEventAlert::setupDialogState()
{
	m_width = UIScaleNum(300);
	const float textWidth = m_width - UIScaleNum(15) * 2;
	int stringWidth;
	int headerHeight;
	int descriptionHeight;
	int costHeight;
	FONT_MAP_POPOVER_HEADER->SizeString_Paragraph(m_header, stringWidth, headerHeight, textWidth);
	FONT_MAP_POPOVER_KG_HEADER->SizeString_Paragraph(m_challenegeName, stringWidth, descriptionHeight, textWidth);
	FONT_MAP_POPOVER_DESC->SizeString_Paragraph(m_description, stringWidth, costHeight, textWidth);
	Sexy::Image* image = IMAGE_UI_GENERIC_PURPLEBUTTON;
	m_height = UIScaleNum(60) + headerHeight + descriptionHeight + costHeight + image->mHeight;
	m_okayButton->mVisible = true;
}
void WorldMapEventAlert::drawOtherWorldDialog(Sexy::Graphics* i_g)
{
	const int padding = UIScaleNum(15);
	const Rect rect(m_location.mX + padding, m_location.mY + UIScaleNum(12), m_width - padding * 2, m_okayButton->mY - UIScaleNum(24) - m_location.mY);
	int y = rect.mY;

	FONT_MAP_POPOVER_KG_HEADER->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_challenegeName, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Header);

	int stringWidth;
	int stringHeight;
	int descriptionWidth;
	int descriptionHeight;
	FONT_MAP_POPOVER_KG_HEADER->SizeString_Paragraph(m_challenegeName, stringWidth, stringHeight, rect.mWidth);
	y += UIScaleNum(0) + stringHeight;

	FONT_MAP_POPOVER_HEADER->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_header, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Header);
	FONT_MAP_POPOVER_HEADER->SizeString_Paragraph(m_header, stringWidth, stringHeight, rect.mWidth);
	y += UIScaleNum(0) + stringHeight;

	Sexy::Image* divider = IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER;
	i_g->DrawImage(divider, rect.mX - UIScaleNum(0), y, rect.mWidth + UIScaleNum(0) * 2, IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER->GetHeight());
	y += IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER->GetHeight();
	y += UIScaleNum(10);
	y += UIScaleNum(5);

	FONT_MAP_POPOVER_DESC->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_description, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Desc);
	FONT_MAP_POPOVER_DESC->SizeString_Paragraph(m_description, descriptionWidth, descriptionHeight, rect.mWidth);
	y += UIScaleNum(15) + descriptionHeight;

	const int buttonX = rect.mX + rect.mWidth / 2 - UIScaleNum(160) / 2;
	m_okayButton->mY = y;
	m_okayButton->mX = buttonX;
	m_okayButton->mWidth = UIScaleNum(160);
	if (!m_okayButtonPressed)
	{
		Draw3SliceImage(i_g, Rect(buttonX, y, UIScaleNum(160), m_okayButton->mHeight), IMAGE_UI_GENERIC_PURPLEBUTTON);
	}
	else
	{
		Draw3SliceImage(i_g, Rect(buttonX, y, UIScaleNum(160), m_okayButton->mHeight), IMAGE_UI_GENERIC_PURPLEBUTTON_DOWN);
	}

	FONT_MAP_POPOVER_PURPLE_BTN->SizeString_Paragraph(m_okayButton->mLabel, stringWidth, stringHeight, UIScaleNum(160));
	FONT_MAP_POPOVER_PURPLE_BTN->DrawString_Paragraph(i_g, buttonX, y + m_okayButton->mHeight / 2 - stringHeight / 2, UIScaleNum(160), Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_okayButton->mLabel, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Btn_Label);
}

void WorldMapEventAlert::drawYetiLevelDialog(Sexy::Graphics* i_g)
{
	Rect rect(UIScaleNum(40) + m_location.mX + IMAGE_UI_HUD_WORLDMAP_YATI_HEAD->GetWidth(), m_location.mY + UIScaleNum(12), m_width - UIScaleNum(15) - UIScaleNum(40), m_okayButton->mY - UIScaleNum(24) - m_location.mY);
	int y = rect.mY;

	i_g->DrawImage(IMAGE_UI_HUD_WORLDMAP_YATI_HEAD, UIScaleNum(40) + m_location.mX, UIScaleNum(12) + m_location.mY);

	FONT_MAP_POPOVER_KG_HEADER->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_header, EA::Text::kHALeft, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Header);

	int stringWidth;
	int stringHeight;
	int descriptionWidth;
	int descriptionHeight;
	FONT_MAP_POPOVER_KG_HEADER->SizeString_Paragraph(m_header, stringWidth, stringHeight, rect.mWidth);
	y += UIScaleNum(0) + stringHeight;

	FONT_MAP_POPOVER_HEADER->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_challenegeName, EA::Text::kHALeft, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Header);
	FONT_MAP_POPOVER_HEADER->SizeString_Paragraph(m_challenegeName, stringWidth, stringHeight, rect.mWidth);
	y += UIScaleNum(0) + stringHeight;

	const int padding = UIScaleNum(15);
	rect = Rect(m_location.mX + padding, m_location.mY + UIScaleNum(12), m_width - padding * 2, m_okayButton->mY - UIScaleNum(24) - m_location.mY);

	Sexy::Image* divider = IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER;
	i_g->DrawImage(divider, rect.mX - UIScaleNum(0), y, rect.mWidth + UIScaleNum(0) * 2, IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER->GetHeight());
	y += IMAGE_UI_HUD_WORLDMAP_4PXDIVIDER->GetHeight();
	y += UIScaleNum(10);
	y += UIScaleNum(5);

	FONT_MAP_POPOVER_DESC->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_description, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Desc);
	FONT_MAP_POPOVER_DESC->SizeString_Paragraph(m_description, descriptionWidth, descriptionHeight, rect.mWidth);
	y += descriptionHeight;

	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	profile->DoOnlineRefreshEventTime();
	if (profile->GetPlayYetiLevelCount() <= 0 && profile->IsYetiTutorialPlayed())
	{
		if (gLawnApp->GetRealBeijingTime() > 0)
		{
			m_okayButton->SetVisible(false);
			const SexyString text = LANG_TRANS_SEXY_STRING("[WORLDMAP_YETI_EVENT_NONE]");
			FONT_MAP_POPOVER_DESC->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, text, EA::Text::kHACenter, EA::Text::kVADefault, Color(253, 0, 0));
			FONT_MAP_POPOVER_DESC->SizeString_Paragraph(text, descriptionWidth, descriptionHeight, rect.mWidth);
		}
		else
		{
			m_okayButton->SetVisible(false);
			const SexyString text = LANG_TRANS_SEXY_STRING("[WORLDMAP_YETI_EVENT_NEED_REFRESH]");
			FONT_MAP_POPOVER_DESC->DrawString_Paragraph(i_g, rect.mX, y, rect.mWidth, Sexy::PrimeTypeface::ParagraphHeightUnlimited, text, EA::Text::kHACenter, EA::Text::kVADefault, Color(253, 0, 0));
			FONT_MAP_POPOVER_DESC->SizeString_Paragraph(text, descriptionWidth, descriptionHeight, rect.mWidth);
		}
	}
	else
	{
		m_okayButton->SetVisible(true);
	}
	y += UIScaleNum(20);

	const int buttonY = y;
	const int buttonX = m_location.mX + rect.mWidth / 2 - UIScaleNum(160) / 2;
	m_okayButton->mY = buttonY;
	m_okayButton->mX = buttonX;
	m_okayButton->mWidth = UIScaleNum(160);
	if (m_okayButton->mVisible)
	{
		if (!m_okayButtonPressed)
		{
			Draw3SliceImage(i_g, Rect(buttonX, buttonY, UIScaleNum(160), m_okayButton->mHeight), IMAGE_UI_GENERIC_PURPLEBUTTON);
		}
		else
		{
			Draw3SliceImage(i_g, Rect(buttonX, buttonY, UIScaleNum(160), m_okayButton->mHeight), IMAGE_UI_GENERIC_PURPLEBUTTON_DOWN);
		}

		if (m_needBuyYeti)
		{
			Sexy::Image* coin = IMAGE_UI_DIALOG_ASSET_COIN;
			i_g->DrawImage(coin, buttonX + UIScaleNum(15), buttonY + UIScaleNum(5));
			int textX = IMAGE_UI_DIALOG_ASSET_COIN->GetWidth() + buttonX + UIScaleNum(15);
			const SexyString cost = StrFormat(_S("%d"), m_yetiCoin);
			FONT_REWARD_COST->SizeString_Paragraph(cost, stringWidth, stringHeight, UIScaleNum(160));
			FONT_REWARD_COST->DrawString_Paragraph(i_g, textX, buttonY + m_okayButton->mHeight / 2 - stringHeight / 2, UIScaleNum(160), Sexy::PrimeTypeface::ParagraphHeightUnlimited, cost, EA::Text::kHALeft, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Btn_Label);
			textX += UIScaleNum(2) + stringWidth;
			FONT_MAP_POPOVER_PURPLE_BTN->SizeString_Paragraph(m_okayButton->mLabel, stringWidth, stringHeight, UIScaleNum(160));
			FONT_MAP_POPOVER_PURPLE_BTN->DrawString_Paragraph(i_g, textX, buttonY + m_okayButton->mHeight / 2 - stringHeight / 2, UIScaleNum(160), Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_okayButton->mLabel, EA::Text::kHALeft, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Btn_Label);
		}
		else
		{
			FONT_MAP_POPOVER_PURPLE_BTN->SizeString_Paragraph(m_okayButton->mLabel, stringWidth, stringHeight, UIScaleNum(160));
			FONT_MAP_POPOVER_PURPLE_BTN->DrawString_Paragraph(i_g, buttonX, buttonY + m_okayButton->mHeight / 2 - stringHeight / 2, UIScaleNum(160), Sexy::PrimeTypeface::ParagraphHeightUnlimited, m_okayButton->mLabel, EA::Text::kHACenter, EA::Text::kVADefault, PrimeText_Game::Color_Popover_Btn_Label);
		}
	}
}
