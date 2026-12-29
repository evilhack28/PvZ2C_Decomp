//
//  ZombieTreasureYeti.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePropertySheet.h"
#include "ZombieTreasureYeti.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieTreasureYeti);

void ZombieTreasureYeti::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieTreasureYeti);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_countdownStarted);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_countdown);
		REFLECTION_CLASSBUILDER_FIELD(int8, m_damageIndex);
	REFLECTION_CLASSBUILDER_END(ZombieTreasureYeti);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(WalkBackward, ZS_TreasureYeti_WalkBackward);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieTreasureYetiProps);

void ZombieTreasureYetiProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieTreasureYetiProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, WalkTime);
	REFLECTION_CLASSBUILDER_END(ZombieTreasureYetiProps);
}
