//
//  GeneralTaskPennyLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPennyLevelListener);

/////////////// Listener ///////////////

void GeneralTaskPennyLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskPennyLevelListener::onLevelEnded));
	NeedRemoveListener = true;
}

int GeneralTaskPennyLevelListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(4))
	{
		gQuickJumpUtil->ShowPennyRift();
		return 1;
	}
	return 0;
}

void GeneralTaskPennyLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isPennyLevel)
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPennyLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPennyLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPennyLevelListener);

}
