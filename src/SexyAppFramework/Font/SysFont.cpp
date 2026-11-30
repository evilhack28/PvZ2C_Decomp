//
//  SysFont.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"

#include "SysFont.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(SysFont);

/////////////// Lifecycle ///////////////

SysFont::SysFont(const std::string& theFace, int thePointSize, bool bold, bool italics, bool underline)
{
	ReInit();
}

SysFont::SysFont(SexyAppBase* theApp, const std::string& theFace, int thePointSize, int theScript, bool bold, bool italics, bool underline)
{
	ReInit();
}

SysFont::SysFont(const SysFont& theSysFont)
{
	ReInit();
}

SysFont::~SysFont()
{
}

/////////////// Accessors ///////////////

ImageFont* SysFont::CreateImageFont()
{
	return mImageFont;
}

Font* SysFont::Duplicate()
{
	return new SysFont(*this);
}
