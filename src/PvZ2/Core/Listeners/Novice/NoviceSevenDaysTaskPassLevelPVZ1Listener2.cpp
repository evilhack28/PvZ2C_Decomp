//
//  NoviceSevenDaysTaskPassLevelPVZ1Listener2.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "PVZ1ModeUtils.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskPassLevelPVZ1Listener2);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskPassLevelPVZ1Listener2::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskPassLevelPVZ1Listener2::onLevelEnded));
	NeedRemoveListener = true;
}

int NoviceSevenDaysTaskPassLevelPVZ1Listener2::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowPvz1();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskPassLevelPVZ1Listener2::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data && PVZ1ModeUtils::IsPlayingPVZ1Level() && (!data->NeedWin || i_defTask->isWin))
		CounterAdd();
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskPassLevelPVZ1Listener2::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskPassLevelPVZ1Listener2);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskPassLevelPVZ1Listener2);
}
