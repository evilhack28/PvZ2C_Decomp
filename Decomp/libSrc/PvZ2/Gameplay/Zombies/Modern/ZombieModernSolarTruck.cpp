//
//  ZombieModernSolarTruck.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernSolarTruck.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernSolarTruck);

RT_CLASS_IMPLEMENT(ZombieModernSolarTruckProps);

void ZombieModernSolarTruckProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernSolarTruckProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieModernSolarTruckProps);
}
