//
//  ZombieDrink.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDrink.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDrink);

void ZombieDrink::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDrink);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bCrazy);
	REFLECTION_CLASSBUILDER_END(ZombieDrink);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(BecomeCrazy, ZS_Drink_BecomeCrazy);
		STATEMACHINE_BUILDER_ADDSTATE(Recover, ZS_Drink_Recover);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDrinkProps);

void ZombieDrinkProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDrinkProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieDrinkProps);
}
