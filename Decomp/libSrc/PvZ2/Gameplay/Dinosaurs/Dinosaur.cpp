//
//  Dinosaur.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Dinosaur.h"
#include "StateMachineTableBuilder.h"

Dinosaur::~Dinosaur()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurPropertySheet);

void DinosaurPropertySheet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurPropertySheet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CreaturePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, ActivationGridX);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, Timeout);
	REFLECTION_CLASSBUILDER_END(DinosaurPropertySheet);
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(Dinosaur);

void Dinosaur::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Dinosaur);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Creature);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_timeout);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_isZombossLevel);
	REFLECTION_CLASSBUILDER_END(Dinosaur);

	STATEMACHINE_BUILDER_BEGIN(CreatureState);
		STATEMACHINE_BUILDER_ADDSTATE(Active_Ready, CS_DINO_Active_Ready);
		STATEMACHINE_BUILDER_ADDSTATE(Active_Action, CS_DINO_Active_Action);
		STATEMACHINE_BUILDER_ADDSTATE(Run_Away, CS_DINO_Run_Away);
		STATEMACHINE_BUILDER_ADDSTATE(Charmed_Active_Ready, CS_DINO_Charmed_Active_Ready);
		STATEMACHINE_BUILDER_ADDSTATE(Charmed_Active_Action, CS_DINO_Charmed_Active_Action);
	STATEMACHINE_BUILDER_END();
}

void Dinosaur::activate()
{
}
