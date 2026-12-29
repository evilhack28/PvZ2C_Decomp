//
//  ZombieAirbubble.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAirbubble.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAirbubble);

void ZombieAirbubble::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAirbubble);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_attaching);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_startingPos);
	REFLECTION_CLASSBUILDER_END(ZombieAirbubble);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FlyToTarget, ZS_AB_FlyToTarget);
		STATEMACHINE_BUILDER_ADDSTATE(AttachingToPlant, ZS_AB_AttachingToPlant);
		STATEMACHINE_BUILDER_ADDSTATE(AttachedToPlant, ZS_AB_AttachedToPlant);
		STATEMACHINE_BUILDER_ADDSTATE(PickingUpPlant, ZS_AB_PickingUpPlant);
		STATEMACHINE_BUILDER_ADDSTATE(DestroyingPlant, ZS_AB_DestroyingPlant);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingAway, ZS_AB_FlyingAway);
	STATEMACHINE_BUILDER_END();
}
