//
//  BossChallengeTimer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "UIBossChallengeTimer.h"
#include "ReflectionBuilder.h"

BossChallengeTimer::BossChallengeTimer()
{
	m_start = 0;
}

BossChallengeTimer::~BossChallengeTimer()
{
}

RT_CLASS_IMPLEMENT(BossChallengeTimer);

void BossChallengeTimer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BossChallengeTimer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(BossChallengeTimer);
}
