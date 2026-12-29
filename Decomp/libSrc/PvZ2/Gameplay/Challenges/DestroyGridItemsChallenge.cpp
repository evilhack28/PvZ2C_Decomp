//
//  DestroyGridItemsChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "DestroyGridItemsChallenge.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DestroyGridItemsChallenge);

RT_CLASS_IMPLEMENT(DestroyGridItemsChallengeProps);

void DestroyGridItemsChallengeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DestroyGridItemsChallengeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, GridItemsToDestroy);
	REFLECTION_CLASSBUILDER_END(DestroyGridItemsChallengeProps);
}
