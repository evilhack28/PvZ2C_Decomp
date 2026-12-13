//
//  ZombieModernBalloon.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernBalloon.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernBalloon);

void ZombieModernBalloon::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernBalloon);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

	REFLECTION_CLASSBUILDER_END(ZombieModernBalloon);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingUp, ZS_BALLOON_Flying_Up);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingOver, ZS_BALLOON_Flying_Over);
		STATEMACHINE_BUILDER_ADDSTATE(FlyingDown, ZS_BALLOON_Flying_Down);
		STATEMACHINE_BUILDER_ADDSTATE(Pop, ZS_BALLOON_Pop);
	STATEMACHINE_BUILDER_END();
}
