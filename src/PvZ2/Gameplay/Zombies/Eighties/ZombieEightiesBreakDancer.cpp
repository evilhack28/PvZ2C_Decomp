//
//  ZombieEightiesBreakDancer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesBreakDancer.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEightiesBreakDancer);

void ZombieEightiesBreakDancer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEightiesBreakDancer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_isJamming);
	REFLECTION_CLASSBUILDER_END(ZombieEightiesBreakDancer);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(StartToss, ZS_StartToss);
		STATEMACHINE_BUILDER_ADDSTATE(Tossing, ZS_Tossing);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEightiesBreakDancerProps);

void ZombieEightiesBreakDancerProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEightiesBreakDancerProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(std::string, JamStyle);
		REFLECTION_CLASSBUILDER_FIELD(Rect, TossTargetRect);
	REFLECTION_CLASSBUILDER_END(ZombieEightiesBreakDancerProps);
}

ZombieEightiesBreakDancer::ZombieEightiesBreakDancer()
{
	m_isJamming = 0;
}
