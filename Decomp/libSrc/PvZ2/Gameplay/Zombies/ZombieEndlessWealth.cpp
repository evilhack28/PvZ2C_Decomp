//
//  ZombieEndlessWealth.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEndlessWealth.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEndlessWealth);

void ZombieEndlessWealth::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEndlessWealth);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(Rect, m_attackRect);
		REFLECTION_CLASSBUILDER_FIELD(float, m_backwardTotalLength);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_playingAnim);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<BoardEntity>, m_target);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_isOutMoveupDown);
	REFLECTION_CLASSBUILDER_END(ZombieEndlessWealth);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(MoveUpDown, ZS_EndlessWealth_MoveUpDown);
		STATEMACHINE_BUILDER_ADDSTATE(Escape, ZS_EndlessWealth_Escape);
		STATEMACHINE_BUILDER_ADDSTATE(Backward, ZS_EndlessWealth_Backward);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEndlessWealthProps);

void ZombieEndlessWealthProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEndlessWealthProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, MoveTime);
	REFLECTION_CLASSBUILDER_END(ZombieEndlessWealthProps);
}
