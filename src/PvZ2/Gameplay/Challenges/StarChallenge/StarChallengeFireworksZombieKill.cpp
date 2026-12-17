//
//  StarChallengeFireworksZombieKill.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeFireworksZombieKill.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarChallengeFireworksZombieKill);

RT_CLASS_IMPLEMENT(StarChallengeFireworksZombieKillProps);

void StarChallengeFireworksZombieKillProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeFireworksZombieKillProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengeFireworksZombieKillProps);
}
