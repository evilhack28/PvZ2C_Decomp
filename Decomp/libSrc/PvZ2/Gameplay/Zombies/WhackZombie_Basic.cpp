//
//  WhackZombie_Basic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "PVZ1WhackZombieModule.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(WhackZombie_Basic);

void WhackZombie_Basic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WhackZombie_Basic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieBasic);

	REFLECTION_CLASSBUILDER_END(WhackZombie_Basic);
}
