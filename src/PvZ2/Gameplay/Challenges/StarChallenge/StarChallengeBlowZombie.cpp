//
//  StarChallengeBlowZombie.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeBlowZombie.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarChallengeBlowZombie);

RT_CLASS_IMPLEMENT(StarChallengeBlowZombieProps);

void StarChallengeBlowZombieProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeBlowZombieProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengeBlowZombieProps);
}
