//
//  GeneralTaskPassWorldLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPassWorldLevelListener);

/////////////// Listener ///////////////

GeneralTaskPassWorldLevelListener::GeneralTaskPassWorldLevelListener()
{
}

GeneralTaskPassWorldLevelListener::~GeneralTaskPassWorldLevelListener()
{
	RemoveListener();
}

void GeneralTaskPassWorldLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskPassWorldLevelListener::onLevelEnded));
	NeedRemoveListener = true;
}

void GeneralTaskPassWorldLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isNormalLevel && !i_defTask->isPennyLevel && i_defTask->isWin)
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPassWorldLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPassWorldLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPassWorldLevelListener);

}
