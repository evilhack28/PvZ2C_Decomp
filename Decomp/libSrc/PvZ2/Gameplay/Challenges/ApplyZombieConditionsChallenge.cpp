//
//  ApplyZombieConditionsChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ApplyZombieConditionsChallenge.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ApplyZombieConditionsChallenge);

RT_CLASS_IMPLEMENT(ApplyZombieConditionsChallengeProps);

void ApplyZombieConditionsChallengeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ApplyZombieConditionsChallengeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, NumZombieConditionsToApply);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<ZombieConditions>, ConditionToInflict);
	REFLECTION_CLASSBUILDER_END(ApplyZombieConditionsChallengeProps);
}
