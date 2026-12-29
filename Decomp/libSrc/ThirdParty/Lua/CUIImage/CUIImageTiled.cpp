//
//  CUIImageTiled.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIImageTiled.h"
#include "LawnApp.h"
#include "UIHelper.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIImageTiled::CUIImageTiled(const std::string& i_imageName, Rect i_destRect)
{
	m_pImage = gLawnApp->GetUIImageFromStringId(i_imageName);
	m_destRect = i_destRect;
}

CUIImageTiled::~CUIImageTiled()
{
}

/////////////// Draw ///////////////

void CUIImageTiled::DrawAll(ModalFlags* i_flags, Graphics* i_g)
{
	DrawImageTiled(i_g, m_destRect, m_pImage);
	Widget::DrawAll(i_flags, i_g);
}
