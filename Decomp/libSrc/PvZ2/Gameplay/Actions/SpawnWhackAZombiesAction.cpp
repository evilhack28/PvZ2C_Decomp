//
//  SpawnWhackAZombiesAction.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "MinigameWhackAZombieModule.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(SpawnWhackAZombiesAction);

void SpawnWhackAZombiesAction::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(SpawnWhackAZombiesAction);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(SpawnZombiesDelayedFromGridItemsWaveAction);

	REFLECTION_CLASSBUILDER_END(SpawnWhackAZombiesAction);
}
