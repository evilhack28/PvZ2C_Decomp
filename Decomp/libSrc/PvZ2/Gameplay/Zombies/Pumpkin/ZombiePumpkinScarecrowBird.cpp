//
//  ZombiePumpkinScarecrowBird.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePumpkinScarecrowBird.h"
#include "StateMachineTableBuilder.h"

void ZombiePumpkinScarecrowBird::onTurnedToAsh()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePumpkinScarecrowBird);

void ZombiePumpkinScarecrowBird::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantCache);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, plantPos);
		REFLECTION_CLASSBUILDER_FIELD(uint, plantState);
		REFLECTION_CLASSBUILDER_FIELD(int, plantRow);
	REFLECTION_CLASSBUILDER_END(PlantCache);

	REFLECTION_CLASSBUILDER_BEGIN(ZombiePumpkinScarecrowBird);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(PlantCache, m_plantCache);
		REFLECTION_CLASSBUILDER_FIELD(float, m_birdCryTimer);
	REFLECTION_CLASSBUILDER_END(ZombiePumpkinScarecrowBird);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FlyToTarget, ZS_PUMPKIN_SCARECROW_BIRD_FlyToTarget);
		STATEMACHINE_BUILDER_ADDSTATE(AttachedToPlant, ZS_PUMPKIN_SCARECROW_BIRD_AttachedToPlant);
		STATEMACHINE_BUILDER_ADDSTATE(PickingUpPlant, ZS_PUMPKIN_SCARECROW_BIRD_PickingUpPlant);
		STATEMACHINE_BUILDER_ADDSTATE(DestroyingPlant, ZS_PUMPKIN_SCARECROW_BIRD_DestroyingPlant);
		STATEMACHINE_BUILDER_ADDSTATE(Returning, ZS_PUMPKIN_SCARECROW_BIRD_Returning);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingAway, ZS_PUMPKIN_SCARECROW_BIRD_FlyingAway);
		STATEMACHINE_BUILDER_ADDSTATE(FlyToScarecrow, ZS_PUMPKIN_SCARECROW_BIRD_FlyToScarecrow);
	STATEMACHINE_BUILDER_END();
}
