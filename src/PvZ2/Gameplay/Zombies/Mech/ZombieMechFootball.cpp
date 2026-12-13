//
//  ZombieMechFootball.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMechFootball.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMechFootball);

void ZombieMechFootball::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMechFootball);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieMech);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_activeAnim);
	REFLECTION_CLASSBUILDER_END(ZombieMechFootball);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Push, ZS_MF_Push);
		STATEMACHINE_BUILDER_ADDSTATE(Throw, ZS_MF_Throw);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMechFootballProps);

void ZombieMechFootballProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMechFootballProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieMechProps);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ProjectilePropertySheet>, Football);
	REFLECTION_CLASSBUILDER_END(ZombieMechFootballProps);
}
