//
//  ZombieFutureImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieFutureImp.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieFutureImp);

void ZombieFutureImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieFutureImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieImp);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_stunDuration);
	REFLECTION_CLASSBUILDER_END(ZombieFutureImp);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FutureImpEMPeachStun, ZS_FUTUREIMP_EMPeachStun);
	STATEMACHINE_BUILDER_END();
}
