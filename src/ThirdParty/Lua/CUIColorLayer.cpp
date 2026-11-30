//
//  CUIColorLayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIColorLayer.h"
#include "SexyAppFramework/Graphics.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIColorLayer::CUIColorLayer()
{
}

CUIColorLayer::CUIColorLayer(const Color& i_color)
	: m_layerColor(i_color)
{
}

CUIColorLayer::~CUIColorLayer()
{
}

/////////////// Accessors ///////////////

void CUIColorLayer::SetLayerColor(const Color& i_color)
{
	m_layerColor = i_color;
}

const Color& CUIColorLayer::GetLayerColor() const
{
	return m_layerColor;
}

/////////////// Draw ///////////////

void CUIColorLayer::DrawAll(ModalFlags* i_flags, Graphics* i_g)
{
	GraphicsAutoState state(i_g);
	i_g->ClearClipRect();
	i_g->mTransX = 0;
	i_g->mTransY = 0;
	i_g->SetColor(Color(m_layerColor.mRed, m_layerColor.mGreen, m_layerColor.mBlue, m_layerColor.mAlpha));
	i_g->FillRect(0, 0, mWidth, mHeight);
	Widget::DrawAll(i_flags, i_g);
}
