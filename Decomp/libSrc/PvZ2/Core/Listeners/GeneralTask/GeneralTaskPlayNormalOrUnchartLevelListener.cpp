//
//  GeneralTaskPlayNormalOrUnchartLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "PVZ2UnchartedModeUtils.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPlayNormalOrUnchartLevelListener);

/////////////// Listener ///////////////

void GeneralTaskPlayNormalOrUnchartLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskPlayNormalOrUnchartLevelListener::onLevelEnded));
	NeedRemoveListener = true;
}

void GeneralTaskPlayNormalOrUnchartLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isNormalLevel || PVZ2UnchartedModeUtils::IsPlayingPVZ2UnchartedModeLevel())
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPlayNormalOrUnchartLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPlayNormalOrUnchartLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPlayNormalOrUnchartLevelListener);

}
