//
//  ZombiePirateParrot.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePirateParrot.h"
#include "StateMachineTableBuilder.h"

void ZombiePirateParrot::onTurnedToAsh()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePirateParrot);

void ZombiePirateParrot::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantCache);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, plantPos);
		REFLECTION_CLASSBUILDER_FIELD(uint, plantState);
		REFLECTION_CLASSBUILDER_FIELD(int, plantRow);
	REFLECTION_CLASSBUILDER_END(PlantCache);

	REFLECTION_CLASSBUILDER_BEGIN(ZombiePirateParrot);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(PlantCache, m_plantCache);
	REFLECTION_CLASSBUILDER_END(ZombiePirateParrot);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FlyToTarget, ZS_P_FlyToTarget);
		STATEMACHINE_BUILDER_ADDSTATE(AttachedToPlant, ZS_P_AttachedToPlant);
		STATEMACHINE_BUILDER_ADDSTATE(PickingUpPlant, ZS_P_PickingUpPlant);
		STATEMACHINE_BUILDER_ADDSTATE(DestroyingPlant, ZS_P_DestroyingPlant);
		STATEMACHINE_BUILDER_ADDSTATE(Returning, ZS_P_Returning);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingAway, ZS_P_FlyingAway);
	STATEMACHINE_BUILDER_END();
}
