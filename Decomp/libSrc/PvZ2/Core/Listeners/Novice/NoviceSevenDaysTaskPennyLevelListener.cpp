//
//  NoviceSevenDaysTaskPennyLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskPennyLevelListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskPennyLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data)
	{
		gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskPennyLevelListener::onLevelEnded));
		NeedRemoveListener = true;
	}
}

int NoviceSevenDaysTaskPennyLevelListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(4))
	{
		gQuickJumpUtil->ShowPennyRift();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskPennyLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data && i_defTask->isPennyLevel && (!data->NeedWin || i_defTask->isWin) && (!data->IsBossLevel || i_defTask->isPennyBoss) && (data->PennyDiffculty == -1 || data->PennyDiffculty == i_defTask->pennyDifficulty))
		CounterAdd();
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskPennyLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskPennyLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskPennyLevelListener);
}
