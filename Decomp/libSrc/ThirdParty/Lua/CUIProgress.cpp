//
//  CUIProgress.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIProgress.h"
#include "LawnApp.h"
#include "UIHelper.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIProgress::CUIProgress(const char* i_imageName)
{
	m_progress = 0;
	m_pImage = gLawnApp->GetUIImageFromStringId(i_imageName);
}

CUIProgress::~CUIProgress()
{
}

/////////////// Accessors ///////////////

void CUIProgress::SetProgress(float i_progress)
{
	m_progress = i_progress;
}

/////////////// Draw ///////////////

void CUIProgress::Draw(Graphics* g)
{
	if (m_progress <= 0 || !m_pImage)
		return;

	Rect rect(mX, mY, mWidth * m_progress, mHeight);
	Draw9SliceImage(g, rect, m_pImage);
}
