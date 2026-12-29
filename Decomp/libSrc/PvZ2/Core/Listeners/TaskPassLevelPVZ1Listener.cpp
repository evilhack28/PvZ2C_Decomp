//
//  TaskPassLevelPVZ1Listener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "QuickJumpUtil.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Logic ///////////////

void TaskPassLevelPVZ1Listener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &TaskPassLevelPVZ1Listener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

int TaskPassLevelPVZ1Listener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowPvz1();
		return 1;
	}
	return 0;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(TaskPassLevelPVZ1Listener);

void TaskPassLevelPVZ1Listener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(TaskPassLevelPVZ1Listener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(TaskPassLevelPVZ1Listener);
}
