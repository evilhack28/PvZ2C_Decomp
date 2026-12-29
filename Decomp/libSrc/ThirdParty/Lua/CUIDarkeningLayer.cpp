//
//  CUIDarkeningLayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIDarkeningLayer.h"
#include "SexyAppFramework/Graphics.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIDarkeningLayer::CUIDarkeningLayer(float i_backgroundAlpha)
{
	m_backgroundAlpha = i_backgroundAlpha;
}

CUIDarkeningLayer::~CUIDarkeningLayer()
{
}

/////////////// Draw ///////////////

void CUIDarkeningLayer::DrawAll(ModalFlags* i_flags, Graphics* i_g)
{
	GraphicsAutoState state(i_g);
	int alpha = (int)(m_backgroundAlpha * 255.0f);
	i_g->ClearClipRect();
	i_g->mTransX = 0;
	i_g->mTransY = 0;
	i_g->SetColor(Color(0, 0, 0, alpha));
	i_g->FillRect(0, 0, mWidth, mHeight);
	Widget::DrawAll(i_flags, i_g);
}
