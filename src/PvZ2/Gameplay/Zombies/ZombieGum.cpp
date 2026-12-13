//
//  ZombieGum.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGum.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieGumProps);

void ZombieGumProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGumProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(DamageLifetime, DamagePhases);
	REFLECTION_CLASSBUILDER_END(ZombieGumProps);
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieGum);

void ZombieGum::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGum);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Zombie>, m_owner);
	REFLECTION_CLASSBUILDER_END(ZombieGum);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(GumIntro, ZS_GUM_GumIntro);
		STATEMACHINE_BUILDER_ADDSTATE(GumDeath, ZS_GUM_GumDeath);
	STATEMACHINE_BUILDER_END();
}
