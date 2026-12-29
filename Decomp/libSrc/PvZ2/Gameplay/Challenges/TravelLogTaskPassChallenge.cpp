//
//  TravelLogTaskPassChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogTask.h"
#include "ReflectionBuilder.h"

TravelLogTaskPassChallenge::TravelLogTaskPassChallenge()
{
}

RT_CLASS_IMPLEMENT(TravelLogTaskPassChallenge);

void TravelLogTaskPassChallenge::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(TravelLogTaskPassChallenge);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(TravelLogTask);

	REFLECTION_CLASSBUILDER_END(TravelLogTaskPassChallenge);
}
