//
//  CUIWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIWidget.h"

using namespace Lua;

/////////////// Lifecycle ///////////////

CUIWidget::CUIWidget()
{
}

CUIWidget::~CUIWidget()
{
	RemoveAllWidgets(true, true);
}
