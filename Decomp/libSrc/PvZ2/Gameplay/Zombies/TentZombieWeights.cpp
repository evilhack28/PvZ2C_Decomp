//
//  TentZombieWeights.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "GridItemZombieTent.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(TentZombieWeights);

void TentZombieWeights::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(TentZombieWeights);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BasicZombieWeights);

		REFLECTION_CLASSBUILDER_FIELD(int, Level);
	REFLECTION_CLASSBUILDER_END(TentZombieWeights);
}
