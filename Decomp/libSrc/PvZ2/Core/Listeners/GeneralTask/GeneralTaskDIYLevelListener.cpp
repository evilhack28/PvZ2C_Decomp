//
//  GeneralTaskDIYLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "CustomLevelUtils.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskDIYLevelListener);

/////////////// Listener ///////////////

void GeneralTaskDIYLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskDIYLevelListener::onLevelEnded));
	NeedRemoveListener = true;
}

void GeneralTaskDIYLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isWin && CustomLevelUtils::IsCustomLevel())
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskDIYLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskDIYLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskDIYLevelListener);

}
