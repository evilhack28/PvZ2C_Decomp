//
//  ZombiePharaoh.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePharaoh.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePharaoh);

void ZombiePharaoh::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePharaoh);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_helmDamageIndex);
	REFLECTION_CLASSBUILDER_END(ZombiePharaoh);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(BustingOut, ZS_Pharaoh_BustingOut);
	STATEMACHINE_BUILDER_END();
}
