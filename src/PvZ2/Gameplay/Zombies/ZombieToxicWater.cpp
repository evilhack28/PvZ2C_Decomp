//
//  ZombieToxicWater.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieToxicWater.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieToxicWater);

void ZombieToxicWater::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieToxicWater);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int, _state);
		REFLECTION_CLASSBUILDER_FIELD(bool, _startCharge);
	REFLECTION_CLASSBUILDER_END(ZombieToxicWater);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Throw, ZS_ToxicWater_Throw);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieToxicWaterProps);

void ZombieToxicWaterProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieToxicWaterProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ProjectilePropertySheet>, Projectile);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, _throwChargeTimeThreshold);
	REFLECTION_CLASSBUILDER_END(ZombieToxicWaterProps);
}
