//
//  ZombieSkyCity.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSkyCity.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSkyCity);

RT_CLASS_IMPLEMENT(ZombieSkyCityProps);

void ZombieSkyCityProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSkyCityProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieWithActionsProps);

		REFLECTION_CLASSBUILDER_FIELD(Point, FindAirShipOffset);
		REFLECTION_CLASSBUILDER_FIELD(float, DamageValue);
	REFLECTION_CLASSBUILDER_END(ZombieSkyCityProps);
}
