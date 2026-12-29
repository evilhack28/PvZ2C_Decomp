//
//  ZombieCarnieDove.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCarnieMagician.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCarnieDove);

void ZombieCarnieDove::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCarnieDove);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePirateParrot);

	REFLECTION_CLASSBUILDER_END(ZombieCarnieDove);
}
