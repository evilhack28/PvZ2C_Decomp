//
//  StarChallengeTentZombieKill.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeTentZombieKill.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarChallengeTentZombieKill);

RT_CLASS_IMPLEMENT(StarChallengeTentZombieKillProps);

void StarChallengeTentZombieKillProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeTentZombieKillProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengeTentZombieKillProps);
}
