//
//  HandWidget.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "HandWidget.h"

#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/SexyApp.h"
#include "PvZ/ResourceHelpers.h"

#include "YTS.h"

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_FINGER_XY("IMAGE_UI_GENERIC_FINGER_XY");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_CHECK("IMAGE_UI_GENERIC_CHECK");

/////////////// Lifecycle ///////////////

HandWidget::HandWidget()
{
	m_imgHand = nullptr;
	m_x = Sexy::gSexyApp->mWidth / 2;
	m_y = Sexy::gSexyApp->mHeight / 2;
	m_targetX = m_x;
	m_targetY = m_y;
	m_stepX = 0.0;
	m_stepY = 0.0;
	m_moveTime = 0.05f;
	m_maxScale = 1.2f;
	m_minScale = 0.8f;
	m_scale = 0.8f;
	m_scaleTime = 0.2f;
	YTS::XYLOGI("HandWidget::HandWidget(const std::string name)---0");
	OnInitialize();
}

void HandWidget::OnInitialize()
{
	Resize(0, 0, Sexy::gSexyApp->mWidth, Sexy::gSexyApp->mHeight);
	mMouseVisible = false;
	SetDisabled(true);
	mClip = false;
	mZOrder = 999999996;
}

void HandWidget::AddedToManager(Sexy::WidgetManager* theWidgetManager)
{
	YTS::XYLOGI("HandWidget::AddedToManager---0");
	Sexy::Widget::AddedToManager(theWidgetManager);
	Resize(mParent->GetAbsPos().mX, mParent->GetAbsPos().mY, mWidth, mHeight);
	YTS::XYLOGI("HandWidget::AddedToManager---1---pos:%d,%d", mParent->GetAbsPos().mX, mParent->GetAbsPos().mY);
	YTS::XYLOGI("HandWidget::AddedToManager---2");
}

/////////////// Drawing ///////////////

Sexy::Image* HandWidget::HandImgGet()
{
	if (m_imgHand == nullptr)
	{
		m_imgHand = IMAGE_UI_GENERIC_FINGER_XY;
		if (m_imgHand)
			YTS::XYLOGE("m_imgHand == %p, IMAGE_UI_GENERIC_FINGER_XY == %p, (%d,%d)", m_imgHand, (Sexy::Image*)IMAGE_UI_GENERIC_FINGER_XY, IMAGE_UI_GENERIC_FINGER_XY->GetWidth(), IMAGE_UI_GENERIC_FINGER_XY->GetHeight());
	}
	if (m_imgHand == nullptr)
	{
		m_imgHand = IMAGE_UI_GENERIC_CHECK;
		if (m_imgHand)
			YTS::XYLOGE("m_imgHand == %p, IMAGE_UI_GENERIC_CHECK == %p, (%d,%d)", m_imgHand, (Sexy::Image*)IMAGE_UI_GENERIC_CHECK, IMAGE_UI_GENERIC_CHECK->GetWidth(), IMAGE_UI_GENERIC_CHECK->GetHeight());
	}
	if (m_imgHand == nullptr)
		YTS::XYLOGE("m_imgHand === nullptr");
	return m_imgHand;
}

void HandWidget::Draw(Sexy::Graphics* g)
{
	Sexy::Widget::Draw(g);
	if (m_imgHand == nullptr)
		HandImgGet();
	if (m_imgHand)
		g->DrawImage(m_imgHand, (int)m_x, (int)m_y, (int)(m_imgHand->GetWidth() * m_scale), (int)(m_imgHand->GetHeight() * m_scale));
}

void HandWidget::UpdateF(float theFrac)
{
	Sexy::Widget::UpdateF(theFrac);
	if (mUpdateCnt % (int)(m_scaleTime * 200.0f) < (int)(m_scaleTime * 100.0f))
	{
		m_scale += (m_maxScale - m_minScale) / (m_scaleTime * 100.0f) * theFrac;
		if (m_scale > m_maxScale)
			m_scale = m_maxScale;
	}
	else
	{
		m_scale += (m_minScale - m_maxScale) / (m_scaleTime * 100.0f) * theFrac;
		if (m_scale < m_minScale)
			m_scale = m_minScale;
	}

	if (std::abs(m_targetX - m_x) <= std::abs(m_stepX))
		m_x = m_targetX;
	else
		m_x += m_stepX;
	if (std::abs(m_targetY - m_y) <= std::abs(m_stepY))
		m_y = m_targetY;
	else
		m_y += m_stepY;
}

/////////////// Position ///////////////

void HandWidget::MoveTo(double i_x, double i_y)
{
	m_targetX = i_x;
	m_targetY = i_y;
	m_moveTime = 0.05f;
	m_stepX = (m_targetX - m_x) * (0.01 / m_moveTime);
	m_stepY = (m_targetY - m_y) * (0.01 / m_moveTime);
}

std::pair<double, double> HandWidget::GetPosition()
{
	return std::pair<double, double>(m_x, m_y);
}

std::pair<double, double> HandWidget::GetHandPosLeftTop()
{
	YTS::XYLOGI("HandWidget::GetHandPosLeftTop---pos:%f, %f", m_x, m_y);
	return std::pair<double, double>(m_x, m_y);
}

std::pair<double, double> HandWidget::GetHandPosCenter()
{
	std::pair<double, double> pos(m_x, m_y);
	if (m_imgHand)
		pos = std::pair<double, double>(m_x + m_imgHand->mWidth / 2, m_y + m_imgHand->mHeight / 2);
	YTS::XYLOGI("HandWidget::GetHandPosCenter---pos:%f, %f", m_x, m_y);
	return std::pair<double, double>(m_x, m_y);
}

std::pair<double, double> HandWidget::GetHandSize()
{
	std::pair<double, double> size;
	if (m_imgHand)
		size = std::pair<double, double>(m_imgHand->mWidth, m_imgHand->mHeight);
	YTS::XYLOGI("HandWidget::GetHandSize---size:%f, %f", size.first, size.second);
	return size;
}

/////////////// Accessors ///////////////

void HandWidget::SetHandVisible(bool i_visible)
{
	SetVisible(i_visible);
}

bool HandWidget::GetHandVisiable()
{
	return mVisible;
}
