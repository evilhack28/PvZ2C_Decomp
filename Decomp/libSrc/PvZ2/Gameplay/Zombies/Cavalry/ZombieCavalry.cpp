//
//  ZombieCavalry.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCavalry.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCavalry);

void ZombieCavalry::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCavalry);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_damageState);
	REFLECTION_CLASSBUILDER_END(ZombieCavalry);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Entering, ZS_CAVALRY_Entering);
		STATEMACHINE_BUILDER_ADDSTATE(Pawing, ZS_CAVALRY_Pawing);
		STATEMACHINE_BUILDER_ADDSTATE(Running, ZS_CAVALRY_Running);
		STATEMACHINE_BUILDER_ADDSTATE(Rearing, ZS_CAVALRY_Rearing);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCavalryProps);

void ZombieCavalryProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCavalryProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(std::string, RiderType);
	REFLECTION_CLASSBUILDER_END(ZombieCavalryProps);
}

float ZombieCavalry::GetAmberScale()
{
	return 1.0f;
}

void ZombieCavalry::onExitState_Entering(ZombieState i_arg)
{
	onExitState_Walk(i_arg);
}
