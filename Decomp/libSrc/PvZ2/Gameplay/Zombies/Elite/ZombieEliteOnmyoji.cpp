//
//  ZombieEliteOnmyoji.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieOnmyojiElite.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEliteOnmyoji);

void ZombieEliteOnmyoji::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEliteOnmyoji);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieOnmyoji);

	REFLECTION_CLASSBUILDER_END(ZombieEliteOnmyoji);
}

RT_CLASS_IMPLEMENT(ZombieEliteOnmyojiProps);

void ZombieEliteOnmyojiProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEliteOnmyojiProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieOnmyojiProps);

	REFLECTION_CLASSBUILDER_END(ZombieEliteOnmyojiProps);
}
