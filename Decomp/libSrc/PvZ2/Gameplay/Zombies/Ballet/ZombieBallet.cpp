//
//  ZombieBallet.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBallet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBallet);

void ZombieBallet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBallet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_slipEndTime);
		REFLECTION_CLASSBUILDER_FIELD(Sexy::SexyVector3, m_endPosition);
	REFLECTION_CLASSBUILDER_END(ZombieBallet);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Slip, ZS_Ballet_Slip);
		STATEMACHINE_BUILDER_ADDSTATE(Stand, ZS_Ballet_Stand);
	STATEMACHINE_BUILDER_END();
}

void ZombieBalletProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBalletProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, BalletSegmentOffset);
	REFLECTION_CLASSBUILDER_END(ZombieBalletProps);
}
