//
//  ZombiePirateBarrel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePirateBarrel.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePirateBarrel);

void ZombiePirateBarrel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePirateBarrel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Zombie>, m_myPusher);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_burstTime);
	REFLECTION_CLASSBUILDER_END(ZombiePirateBarrel);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(BarrelIdle, ZS_B_BarrelIdle);
		STATEMACHINE_BUILDER_ADDSTATE(BarrelRoll, ZS_B_BarrelRoll);
	STATEMACHINE_BUILDER_END();
}

bool ZombiePirateBarrel::canTargetEntityHeight(BoardEntityHeight i_entityHeight)
{
	return true;
}
