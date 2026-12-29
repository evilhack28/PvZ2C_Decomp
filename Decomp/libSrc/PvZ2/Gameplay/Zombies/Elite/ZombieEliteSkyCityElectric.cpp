//
//  ZombieEliteSkyCityElectric.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSkyCityElectricElite.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEliteSkyCityElectric);

void ZombieEliteSkyCityElectric::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEliteSkyCityElectric);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieSkyCityElectric);

	REFLECTION_CLASSBUILDER_END(ZombieEliteSkyCityElectric);
}

RT_CLASS_IMPLEMENT(ZombieEliteSkyCityElectricProps);

void ZombieEliteSkyCityElectricProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEliteSkyCityElectricProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieSkyCityElectricProps);

	REFLECTION_CLASSBUILDER_END(ZombieEliteSkyCityElectricProps);
}
