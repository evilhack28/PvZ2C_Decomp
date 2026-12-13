//
//  DinosaurYounger.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "DinosaurYounger.h"
#include "StateMachineTableBuilder.h"

DinosaurYounger::DinosaurYounger()
{
	m_numberOfZombiesCarriedAndDropped = 0;
}

DinosaurYounger::~DinosaurYounger()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurYounger);

void DinosaurYounger::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurYounger);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Dinosaur);

		REFLECTION_CLASSBUILDER_FIELD(int, m_numberOfZombiesCarriedAndDropped);
	REFLECTION_CLASSBUILDER_END(DinosaurYounger);

	STATEMACHINE_BUILDER_BEGIN(DinoYoungerState);
		STATEMACHINE_BUILDER_ADDSTATE(Wake, CS_DINOYOUNGER_Wake);
		STATEMACHINE_BUILDER_ADDSTATE(Cry, CS_DINOYOUNGER_Cry);
		STATEMACHINE_BUILDER_ADDSTATE(Caught, CS_DINOYOUNGER_Caught);
		STATEMACHINE_BUILDER_ADDSTATE(CaughtFly, CS_DINOYOUNGER_CaughtFly);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurYoungerPropertySheet);

void DinosaurYoungerPropertySheet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurYoungerPropertySheet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(DinosaurPropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(bool, ShakeEnabled);
	REFLECTION_CLASSBUILDER_END(DinosaurYoungerPropertySheet);
}

bool DinosaurYounger::CanBeCharmed()
{
	return false;
}

void DinosaurYounger::cryAnimDoneHandler()
{
}

void DinosaurYounger::wakeAnimDoneHandler()
{
}

void DinosaurYounger::caughtAnimDoneHandler()
{
}

void DinosaurYounger::Charm()
{
}
