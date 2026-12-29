//
//  StarChallengePlantFreeze.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengePlantFreeze.h"
#include "ReflectionBuilder.h"

StarChallengePlantFreeze::StarChallengePlantFreeze()
{
}

RT_CLASS_IMPLEMENT(StarChallengePlantFreeze);

RT_CLASS_IMPLEMENT(StarChallengePlantFreezeProps);

void StarChallengePlantFreezeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengePlantFreezeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengePlantFreezeProps);
}
