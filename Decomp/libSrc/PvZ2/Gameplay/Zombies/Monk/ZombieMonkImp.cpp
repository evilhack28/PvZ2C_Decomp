//
//  ZombieMonkImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMonkImp.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkImp);

void ZombieMonkImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasJumped);
		REFLECTION_CLASSBUILDER_FIELD(float, m_flySpeedByPixel);
	REFLECTION_CLASSBUILDER_END(ZombieMonkImp);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Preparing, ZS_MI_Preparing);
		STATEMACHINE_BUILDER_ADDSTATE(Jumping, ZS_MI_Jumping);
		STATEMACHINE_BUILDER_ADDSTATE(Flying, ZS_MI_Flying);
		STATEMACHINE_BUILDER_ADDSTATE(Landing, ZS_MI_Landing);
		STATEMACHINE_BUILDER_ADDSTATE(Falling, ZS_MI_Falling);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkImpProps);

void ZombieMonkImpProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkImpProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, FlySpeedByGrid);
	REFLECTION_CLASSBUILDER_END(ZombieMonkImpProps);
}

float ZombieMonkImp::GetAmberScale()
{
	return 0.53f;
}

