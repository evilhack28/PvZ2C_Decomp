//
//  ZombieSpawnerActionProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "WaveActionSpawnZombies.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT_ABSTRACT(ZombieSpawnerActionProps);

void ZombieSpawnerActionProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSpawnerActionProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(WaveActionProperties);

	REFLECTION_CLASSBUILDER_END(ZombieSpawnerActionProps);
}
