//
//  ZombieDinoBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoBasic.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDinoBasic);

void ZombieDinoBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDinoBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieBasic);

	REFLECTION_CLASSBUILDER_END(ZombieDinoBasic);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Dropping, ZDBS_Dropping);
		STATEMACHINE_BUILDER_ADDSTATE(Grabbed, ZDBS_Grabbed);
		STATEMACHINE_BUILDER_ADDSTATE(GrabbedIdle, ZDBS_GrabbedIdle);
	STATEMACHINE_BUILDER_END();
}
