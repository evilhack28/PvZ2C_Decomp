//
//  StarvingChomper.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "StarvingChomper.h"
#include "StateMachineTableBuilder.h"

void StarvingChomper::registerForEvents()
{
}

StarvingChomper::~StarvingChomper()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarvingChomper);

void StarvingChomper::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarvingChomper);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(ChomperBiteStep, m_biteStep);
	REFLECTION_CLASSBUILDER_END(StarvingChomper);

	STATEMACHINE_BUILDER_BEGIN(StarvingChomperState);
		STATEMACHINE_BUILDER_ADDSTATE(INIT, StarvingChomperState_INIT);
		STATEMACHINE_BUILDER_ADDSTATE(STARVING, StarvingChomperState_STARVING);
		STATEMACHINE_BUILDER_ADDSTATE(EATING, StarvingChomperState_EATING);
	STATEMACHINE_BUILDER_END();
}

#include "BoardEntity.h"
void StarvingChomper::onInitialized()
{
	 BoardEntity::onInitialized();
}

#include "StarvingChomper.h"
void StarvingChomper::onUpdate()
{
	 StarvingChomper::Update();
}
