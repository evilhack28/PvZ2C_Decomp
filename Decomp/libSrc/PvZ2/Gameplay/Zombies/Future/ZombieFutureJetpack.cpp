//
//  ZombieFutureJetpack.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieFutureJetpack.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieFutureJetpack);

void ZombieFutureJetpack::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieFutureJetpack);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_jumpMovement);
	REFLECTION_CLASSBUILDER_END(ZombieFutureJetpack);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(DroppingFromSky, ZS_JP_DroppingFromSky);
		STATEMACHINE_BUILDER_ADDSTATE(JumpingOverEntity, ZS_JP_JumpingOverEntity);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieFutureJetpackProps);

void ZombieFutureJetpackProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieFutureJetpackProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(bool, DiscoMode);
	REFLECTION_CLASSBUILDER_END(ZombieFutureJetpackProps);
}
