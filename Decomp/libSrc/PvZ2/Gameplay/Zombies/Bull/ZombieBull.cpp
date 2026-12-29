//
//  ZombieBull.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBull.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBull);

void ZombieBull::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBull);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);
	REFLECTION_CLASSBUILDER_END(ZombieBull);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Entering, ZS_BULL_Entering);
		STATEMACHINE_BUILDER_ADDSTATE(Pawing, ZS_BULL_Pawing);
		STATEMACHINE_BUILDER_ADDSTATE(PreRun, ZS_BULL_PreRun);
		STATEMACHINE_BUILDER_ADDSTATE(Running, ZS_BULL_Running);
		STATEMACHINE_BUILDER_ADDSTATE(Rearing, ZS_BULL_Rearing);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBullProps);

void ZombieBullProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBullProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(Rect, BuckRect);
	REFLECTION_CLASSBUILDER_END(ZombieBullProps);
}

void ZombieBull::onExitState_Entering(ZombieState i_arg)
{
	onExitState_Walk(i_arg);
}
