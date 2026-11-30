//
//  CUIImage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIImage.h"
#include "SexyAppFramework/Graphics.h"
#include "LawnApp.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIImage::CUIImage()
{
	m_bTrans = false;
	m_bDisabled = false;
}

CUIImage::CUIImage(const std::string& i_imageName)
{
	m_bTrans = false;
	m_bDisabled = false;
	m_pImage = gLawnApp->GetUIImageFromStringId(i_imageName);
	if (m_pImage)
	{
		mWidth = m_pImage->GetWidth();
		mHeight = m_pImage->GetHeight();
	}
}

CUIImage::~CUIImage()
{
	RemoveAllWidgets(true, true);
}

/////////////// Accessors ///////////////

int CUIImage::Width()
{
	if (m_pImage)
		return m_pImage->GetWidth();
	return Widget::Width();
}

int CUIImage::Height()
{
	if (m_pImage)
		return m_pImage->GetHeight();
	return Widget::Height();
}

int CUIImage::GetWidth()
{
	if (m_pImage)
		return m_pImage->GetWidth();
	return Widget::Width();
}

int CUIImage::GetHeight()
{
	if (m_pImage)
		return m_pImage->GetHeight();
	return Widget::Height();
}

void CUIImage::SetScale(float x, float y)
{
	m_bTrans = true;
	m_tranForm.Scale(x, y);
}

void CUIImage::SetDisabled(bool disabled)
{
	m_bDisabled = disabled;
}

bool CUIImage::GetDisabled()
{
	return m_bDisabled;
}

/////////////// Update ///////////////

void CUIImage::Update()
{
	Widget::Update();
}

void CUIImage::UpdateF(float theFrac)
{
}

/////////////// Draw ///////////////

void CUIImage::Draw(Graphics* g)
{
	Widget::Draw(g);
}

void CUIImage::DrawAll(ModalFlags* i_flags, Graphics* i_g)
{
	if (m_bDisabled)
	{
		i_g->SetColor(Color(90, 90, 90));
		i_g->SetColorizeImages(true);
	}
	internalDraw(i_g);
	Widget::DrawAll(i_flags, i_g);
}

void CUIImage::internalDraw(Graphics* i_g)
{
	if (m_pImage)
	{
		if (!m_bTrans)
			i_g->DrawImage(m_pImage, 0, 0, mWidth, mHeight);
		else
			i_g->DrawImageTransform(m_pImage, m_tranForm, 0, 0);
	}
}
