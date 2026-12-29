//
//  ZombieGong.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGong.h"
#include "ZombiePropertySheet.h"
#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

void ZombieGong::onLostHead()
{
}

void ZombieGong::onApplyCondition(ZombieConditions i_condition)
{
}

void ZombieGong::onTakeBodyDamage(const DamageInfo& i_damageReceived)
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ZombieGong);

void ZombieGong::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGong);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasGong);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_nextBehaviorTime);
		REFLECTION_CLASSBUILDER_FIELD(float, m_ActionIntervalPVP);
		REFLECTION_CLASSBUILDER_FIELD(ValueRange, m_actionInterval);
	REFLECTION_CLASSBUILDER_END(ZombieGong);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Gongging, ZS_GONG_Gongging);
	STATEMACHINE_BUILDER_END();
}
