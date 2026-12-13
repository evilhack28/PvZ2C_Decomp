//
//  ZombieMonkDrink.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMonkDrink.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkDrink);

void ZombieMonkDrink::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkDrink);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bCrazy);
	REFLECTION_CLASSBUILDER_END(ZombieMonkDrink);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(BecomeCrazy, ZS_MonkDrink_BecomeCrazy);
		STATEMACHINE_BUILDER_ADDSTATE(Recover, ZS_MonkDrink_Recover);
		STATEMACHINE_BUILDER_ADDSTATE(ChargeAttack, ZS_MonkDrink_ChargeAttack);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkDrinkProps);

void ZombieMonkDrinkProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkDrinkProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(Rect, ChargeAttackRect);
	REFLECTION_CLASSBUILDER_END(ZombieMonkDrinkProps);
}
