//
//  ZombieSwashbuckler.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSwashbuckler.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSwashbuckler);

void ZombieSwashbuckler::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSwashbuckler);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

	REFLECTION_CLASSBUILDER_END(ZombieSwashbuckler);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(SwingIntro, ZS_SB_Intro);
		STATEMACHINE_BUILDER_ADDSTATE(SwingSucceed, ZS_SB_SwingSucceed);
		STATEMACHINE_BUILDER_ADDSTATE(SwingFail, ZS_SB_SwingFail);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSwashbucklerProps);

void ZombieSwashbucklerProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSwashbucklerProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, FallIntoDrinkChance);
	REFLECTION_CLASSBUILDER_END(ZombieSwashbucklerProps);
}
