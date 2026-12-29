//
//  StarChallengeSunProduced.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeSunProduced.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarChallengeSunProduced);

RT_CLASS_IMPLEMENT(StarChallengeSunProducedProps);

void StarChallengeSunProducedProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeSunProducedProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(float, TargetSun);
	REFLECTION_CLASSBUILDER_END(StarChallengeSunProducedProps);
}
