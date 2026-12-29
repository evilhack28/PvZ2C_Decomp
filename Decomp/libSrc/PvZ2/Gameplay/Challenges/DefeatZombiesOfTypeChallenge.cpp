//
//  DefeatZombiesOfTypeChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "DefeatZombiesOfTypeChallenge.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DefeatZombiesOfTypeChallenge);

RT_CLASS_IMPLEMENT(DefeatZombiesOfTypeChallengeProps);

void DefeatZombiesOfTypeChallengeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DefeatZombiesOfTypeChallengeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(std::string, Description);
		REFLECTION_CLASSBUILDER_FIELD(int, NumZombiesToKill);
		REFLECTION_CLASSBUILDER_FIELD(ZombieRestrictionSet, TypesToKill);
	REFLECTION_CLASSBUILDER_END(DefeatZombiesOfTypeChallengeProps);
}
