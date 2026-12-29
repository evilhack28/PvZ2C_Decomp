//
//  NewPVPTakeSunMoneyListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "NewPVPUtils.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NewPVPTakeSunMoneyListener);

/////////////// Listener ///////////////

void NewPVPTakeSunMoneyListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::SunChanged, Sexy::MakeDelegate(*this, &NewPVPTakeSunMoneyListener::onTakenSunMoney));
	NeedRemoveListener = true;
}

int NewPVPTakeSunMoneyListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPTakeSunMoneyListener::onTakenSunMoney(int32 i_newCount)
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>() && NewPVPUtils::IsPlayingNewPVP())
		CounterAdd(i_newCount);
}

/////////////// Reflection ///////////////

void NewPVPTakeSunMoneyListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPTakeSunMoneyListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPTakeSunMoneyListener);

}
