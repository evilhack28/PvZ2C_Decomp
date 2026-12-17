//
//  ZombieRenaiGliding.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGliding.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieRenaiGlidingProps);

void ZombieRenaiGlidingProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieRenaiGlidingProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieRenaiGlidingProps);
}
