//
//  ZombieLionDance.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieLionDance.h"
#include "StateMachineTableBuilder.h"

ZombieLionDanceProps::~ZombieLionDanceProps()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieLionDance);

void ZombieLionDance::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieLionDance);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bOnBoard);
	REFLECTION_CLASSBUILDER_END(ZombieLionDance);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(MoveUpDown, ZS_LionDance_MoveUpDown);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieLionDanceProps);

void ZombieLionDanceProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieLionDanceProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, MoveTime);
		REFLECTION_CLASSBUILDER_FIELD(int, MaxColumnReach);
	REFLECTION_CLASSBUILDER_END(ZombieLionDanceProps);
}

bool ZombieLionDance::canTargetEntityHeight(BoardEntityHeight i_entityHeight)
{
	return true;
}
