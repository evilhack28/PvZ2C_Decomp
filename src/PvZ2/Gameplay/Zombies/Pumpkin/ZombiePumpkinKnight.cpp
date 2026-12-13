//
//  ZombiePumpkinKnight.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePumpkinKnight.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePumpkinKnight);

void ZombiePumpkinKnight::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePumpkinKnight);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_pumpkinGhostSummonTimer);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_walkCycled);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<Point>, m_firedGrids);
	REFLECTION_CLASSBUILDER_END(ZombiePumpkinKnight);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Summon, ZS_PUMPKIN_KNIGHT_Summon);
		STATEMACHINE_BUILDER_ADDSTATE(Retreat, ZS_PUMPKIN_KNIGHT_Retreat);
		STATEMACHINE_BUILDER_ADDSTATE(Rebirth, ZS_PUMPKIN_KNIGHT_Rebirth);
		STATEMACHINE_BUILDER_ADDSTATE(Bull_Summon, ZS_PUMPKIN_KNIGHT_Bull_Summon);
		STATEMACHINE_BUILDER_ADDSTATE(Bull_Entering, ZS_PUMPKIN_KNIGHT_Bull_Entering);
		STATEMACHINE_BUILDER_ADDSTATE(Bull_Pawing, ZS_PUMPKIN_KNIGHT_Bull_Pawing);
		STATEMACHINE_BUILDER_ADDSTATE(Bull_Running, ZS_PUMPKIN_KNIGHT_Bull_Running);
		STATEMACHINE_BUILDER_ADDSTATE(Bull_Translate, ZS_PUMPKIN_KNIGHT_Bull_Translate);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePumpkinKnightProps);

void ZombiePumpkinKnightProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePumpkinKnightProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(Rect, AttackRectInPhase2);
	REFLECTION_CLASSBUILDER_END(ZombiePumpkinKnightProps);
}

void ZombiePumpkinKnight::onZombieInitialize()
{
}

void ZombiePumpkinKnight::switchPopAnimRigToPhase2()
{
}

#include "ZombiePumpkinKnight.h"
void ZombiePumpkinKnight::onRetreatStartAnimationDone()
{
	 ZombiePumpkinKnight::playRetreatLoopAnimation();
}
