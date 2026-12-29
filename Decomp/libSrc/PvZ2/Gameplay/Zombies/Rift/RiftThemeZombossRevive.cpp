//
//  RiftThemeZombossRevive.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RiftTheme.h"
#include "ReflectionBuilder.h"

RiftThemeZombossRevive::RiftThemeZombossRevive()
{
	m_reviveCount = 0;
}

RT_CLASS_IMPLEMENT(RiftThemeZombossRevive);

void RiftThemeZombossRevive::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(RiftThemeZombossRevive);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(RiftTheme);

		REFLECTION_CLASSBUILDER_FIELD(int, m_reviveCount);
	REFLECTION_CLASSBUILDER_END(RiftThemeZombossRevive);
}
