//
//  ZombieTowerDefendBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieTowerDefendBasic.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieTowerDefendBasic);

void ZombieTowerDefendBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieTowerDefendBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(float, m_LastPos);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_tWalkUpTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_bIsWalkUp);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_helmDamageIndex);
	REFLECTION_CLASSBUILDER_END(ZombieTowerDefendBasic);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(TowerDefendUp, ZS_TOWERDEFENDBASIC_TowerDefendUp);
		STATEMACHINE_BUILDER_ADDSTATE(TowerDefendDown, ZS_TOWERDEFENDBASIC_TowerDefendDown);
		STATEMACHINE_BUILDER_ADDSTATE(TowerDefendLeft, ZS_TOWERDEFENDBASIC_TowerDefendLeft);
		STATEMACHINE_BUILDER_ADDSTATE(TowerDefendRight, ZS_TOWERDEFENDBASIC_TowerDefendRight);
	STATEMACHINE_BUILDER_END();
}

bool ZombieTowerDefendBasic::NotifyCanTakeSkill(ZombieState i_toState)
{
	return false;
}
