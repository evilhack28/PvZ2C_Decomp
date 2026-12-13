//
//  ZombieRogue.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieRogue.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieRogue);

void ZombieRogue::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieRogue);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_InvisibleStartTime);
	REFLECTION_CLASSBUILDER_END(ZombieRogue);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Casting, ZS_ROGUE_Casting);
	STATEMACHINE_BUILDER_END();
}

void ZombieRogue::OnInvisibleStateChanged(InvisibleState oldState, InvisibleState newState)
{
}
