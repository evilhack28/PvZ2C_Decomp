//
//  ActionPopupAlways.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "WorldMapActions.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ActionPopupAlways);

void ActionPopupAlways::onActivePopupUIClosed()
{
	m_isFinished = true;
	gMessageRouter->Unsubscribe(this);
}
