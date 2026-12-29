//
//  ZombieZombossBlade.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieZombossBlade.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieZombossBlade);

void ZombieZombossBlade::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieZombossBlade);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zomboss);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_dashAfterLanding);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<PopAnimRig>, m_FlyAttackWarningEffect);
	REFLECTION_CLASSBUILDER_END(ZombieZombossBlade);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(TakeShield, ZombossBlade_TakeShield);
		STATEMACHINE_BUILDER_ADDSTATE(Shielding, ZombossBlade_Shielding);
		STATEMACHINE_BUILDER_ADDSTATE(Summon, ZombossBlade_Summon);
		STATEMACHINE_BUILDER_ADDSTATE(Dash, ZombossBlade_Dash);
		STATEMACHINE_BUILDER_ADDSTATE(DashAttack, ZombossBlade_DashAttack);
		STATEMACHINE_BUILDER_ADDSTATE(Chop, ZombossBlade_Chop);
		STATEMACHINE_BUILDER_ADDSTATE(PrepareBladeKee, ZombossBlade_PrepareBladeKee);
		STATEMACHINE_BUILDER_ADDSTATE(TakeBladeKee, ZombossBlade_TakeBladeKee);
		STATEMACHINE_BUILDER_ADDSTATE(ChangeLane, ZombossBlade_ChangeLane);
		STATEMACHINE_BUILDER_ADDSTATE(HangBeforeLanding, ZombossBlade_HangBeforeLanding);
		STATEMACHINE_BUILDER_ADDSTATE(Land, ZombossBlade_Land);
		STATEMACHINE_BUILDER_ADDSTATE(FlyOutsideScreen, ZombossBlade_FlyOutsideScreen);
		STATEMACHINE_BUILDER_ADDSTATE(FlyAttackWarning, ZombossBlade_FlyAttackWarning);
		STATEMACHINE_BUILDER_ADDSTATE(FlyAttack, ZombossBlade_FlyAttack);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieZombossBladeProps);

bool ZombieZombossBlade::IgnoreKillbox() const
{
	return true;
}
