//
//  ZombieWealthGod.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieWealthGod.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieWealthGod);

void ZombieWealthGod::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieWealthGod);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(Rect, m_attackRect);
		REFLECTION_CLASSBUILDER_FIELD(int, m_rowMoveTo);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_playingAnim);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<BoardEntity>, m_target);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_isOutMoveupDown);
	REFLECTION_CLASSBUILDER_END(ZombieWealthGod);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(WakeUp, ZS_WealthGod_WakeUp);
		STATEMACHINE_BUILDER_ADDSTATE(MoveUpDown, ZS_WealthGod_MoveUpDown);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieWealthGodProps);

void ZombieWealthGodProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieWealthGodProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, MoveTime);
	REFLECTION_CLASSBUILDER_END(ZombieWealthGodProps);
}
