//
//  ZombiePVPCannon.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPCannon.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPCannon);

void ZombiePVPCannon::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPCannon);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_ammoRemaining);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_waitTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_outOfAmmoDeath);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<ZombieConditionEntry>, m_pendingConditions);
	REFLECTION_CLASSBUILDER_END(ZombiePVPCannon);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(CannonWaiting, ZS_PCannon_Waiting);
		STATEMACHINE_BUILDER_ADDSTATE(CannonPrepForFire, ZS_PCannon_PrepForFire);
		STATEMACHINE_BUILDER_ADDSTATE(CannonFiring, ZS_PCannon_Firing);
		STATEMACHINE_BUILDER_ADDSTATE(CannonBigFiring, ZS_PCannon_BigFiring);
		STATEMACHINE_BUILDER_ADDSTATE(CannonExplode, ZS_PCannon_Explode);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPCannonProps);

void ZombiePVPCannonProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPCannonProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombiePVPCannonProps);
}

void ZombiePVPCannon::onEnterState_CannonWaiting(ZombieState i_state)
{
	GetAnimRig()->PlayStreetIdle();
}
