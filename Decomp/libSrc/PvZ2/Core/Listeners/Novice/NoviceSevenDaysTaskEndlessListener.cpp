//
//  NoviceSevenDaysTaskEndlessListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "QuickJumpUtil.h"
#include "ProfileUtils.h"
#include "ProfileMgr.h"
#include "DaveTaskMgr.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskEndlessListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskEndlessListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskEndlessListener::onLevelEnded));
	NeedRemoveListener = true;
}

int NoviceSevenDaysTaskEndlessListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt13", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gQuickJumpUtil->ShowEndLess();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskEndlessListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data)
	{
		if (i_defTask->isEndless && (!data->NeedWin || gDaveTaskManager->GetIsEndLevelWin()))
			CounterAdd();
	}
	else if (i_defTask->isEndless && gDaveTaskManager->GetIsEndLevelWin())
		CounterAdd();
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskEndlessListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskEndlessListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskEndlessListener);
}
