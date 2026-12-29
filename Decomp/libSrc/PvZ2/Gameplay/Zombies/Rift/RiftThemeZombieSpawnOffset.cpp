//
//  RiftThemeZombieSpawnOffset.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RiftTheme.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(RiftThemeZombieSpawnOffset);

void RiftThemeZombieSpawnOffset::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(RiftThemeZombieSpawnOffset);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(RiftTheme);

	REFLECTION_CLASSBUILDER_END(RiftThemeZombieSpawnOffset);
}
