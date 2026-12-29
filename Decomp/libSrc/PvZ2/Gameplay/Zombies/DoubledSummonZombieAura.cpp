//
//  DoubledSummonZombieAura.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CardInfluence.h"
#include "ReflectionBuilder.h"

DoubledSummonZombieAura::DoubledSummonZombieAura()
{
	DoubledCounter = 1;
}

RT_CLASS_IMPLEMENT(DoubledSummonZombieAura);

void DoubledSummonZombieAura::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DoubledSummonZombieAura);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(InfluenceAura);

		REFLECTION_CLASSBUILDER_FIELD(int, DoubledCounter);
	REFLECTION_CLASSBUILDER_END(DoubledSummonZombieAura);
}

int DoubledSummonZombieAura::GetSummonRate()
{
	return 2;
}

void DoubledSummonZombieAura::registerForEvents()
{
}
