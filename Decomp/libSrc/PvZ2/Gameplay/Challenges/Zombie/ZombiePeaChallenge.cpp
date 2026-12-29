//
//  ZombiePeaChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RiftChallenges.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePeaChallenge);

void ZombiePeaChallenge::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePeaChallenge);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Challenge);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_plantsHitted);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<class UIWidget>, m_plantCountUI);
	REFLECTION_CLASSBUILDER_END(ZombiePeaChallenge);
}

RT_CLASS_IMPLEMENT(ZombiePeaChallengeProps);

void ZombiePeaChallengeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePeaChallengeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, MaximumPlantsHitted);
	REFLECTION_CLASSBUILDER_END(ZombiePeaChallengeProps);
}
