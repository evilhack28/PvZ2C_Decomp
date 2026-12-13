//
//  DinosaurAnkylosaurus.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "DinosaurAnkylosaurus.h"
#include "StateMachineTableBuilder.h"

DinosaurAnkylosaurus::~DinosaurAnkylosaurus()
{
}

DinosaurAnkylosaurusPropertySheet::~DinosaurAnkylosaurusPropertySheet()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurAnkylosaurus);

void DinosaurAnkylosaurus::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurAnkylosaurus);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Dinosaur);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_timeToFling);
		REFLECTION_CLASSBUILDER_FIELD(int32_t, m_numZombiesTossed);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_usedWalkState);
	REFLECTION_CLASSBUILDER_END(DinosaurAnkylosaurus);

	STATEMACHINE_BUILDER_BEGIN(AnkyloState);
		STATEMACHINE_BUILDER_ADDSTATE(Enter, CS_ANKYLO_Enter);
		STATEMACHINE_BUILDER_ADDSTATE(Withdraw, CS_ANKYLO_Withdraw);
		STATEMACHINE_BUILDER_ADDSTATE(Tail_Fling_Zombies, CS_ANKYLO_Tail_Fling_Zombies);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurAnkylosaurusPropertySheet);

void DinosaurAnkylosaurusPropertySheet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurAnkylosaurusPropertySheet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(DinosaurPropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, PauseBetweenAttacks);
	REFLECTION_CLASSBUILDER_END(DinosaurAnkylosaurusPropertySheet);
}

bool DinosaurAnkylosaurus::ShouldDrawShadow() const
{
	return false;
}
