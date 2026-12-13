//
//  ZombieModernSuperfanImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernSuperfanImp.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernSuperfanImp);

void ZombieModernSuperfanImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernSuperfanImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieImp);

		REFLECTION_CLASSBUILDER_FIELD(int, m_selectedTriggerColumn);
	REFLECTION_CLASSBUILDER_END(ZombieModernSuperfanImp);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(CheerForTheEnd, ZMSIZS_CheerForTheEnd);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernSuperfanImpProps);

void ZombieModernSuperfanImpProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernSuperfanImpProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieModernSuperfanImpProps);
}
