//
//  ArtifactBeeEntity.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-10.
//

#include "SexyAppFramework/Common.h"

#include "ArtifactSubsystem.h"
#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

/////////////// Lifecycle ///////////////

ArtifactBeeEntity::~ArtifactBeeEntity()
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ArtifactBeeEntity);

void ArtifactBeeEntity::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactBeeEntity);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_posLast);
	REFLECTION_CLASSBUILDER_END(ArtifactBeeEntity);

	STATEMACHINE_BUILDER_BEGIN(ABEState);
		STATEMACHINE_BUILDER_ADDSTATE(INIT, ABEState_INIT);
		STATEMACHINE_BUILDER_ADDSTATE(FLYTOTARGET, ABEState_FLYTOTARGET);
		STATEMACHINE_BUILDER_ADDSTATE(ATTACK, ABEState_ATTACK);
		STATEMACHINE_BUILDER_ADDSTATE(FLYAWAY, ABEState_FLYAWAY);
		STATEMACHINE_BUILDER_ADDSTATE(TURNBACK, ABEState_TURNBACK);
		STATEMACHINE_BUILDER_ADDSTATE(END, ABEState_END);
	STATEMACHINE_BUILDER_END();
}

bool ArtifactBeeEntity::isInState(ABEState i_state) const
{
	return m_ABEState.GetState() == i_state;
}
