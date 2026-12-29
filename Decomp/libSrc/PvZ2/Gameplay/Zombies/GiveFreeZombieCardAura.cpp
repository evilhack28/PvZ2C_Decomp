//
//  GiveFreeZombieCardAura.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CardInfluence.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GiveFreeZombieCardAura);

void GiveFreeZombieCardAura::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GiveFreeZombieCardAura);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(InfluenceAura);

	REFLECTION_CLASSBUILDER_END(GiveFreeZombieCardAura);
}
