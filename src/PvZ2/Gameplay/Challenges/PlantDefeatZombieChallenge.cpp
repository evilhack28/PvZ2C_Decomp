//
//  PlantDefeatZombieChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "PlantDefeatZombieChallenge.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(PlantDefeatZombieChallenge);

RT_CLASS_IMPLEMENT(PlantDefeatZombieChallengeProps);

void PlantDefeatZombieChallengeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantDefeatZombieChallengeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, NumZombiesToKill);
	REFLECTION_CLASSBUILDER_END(PlantDefeatZombieChallengeProps);
}
