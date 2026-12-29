//
//  NewPVPFirstBloodListener.cpp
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

RT_CLASS_IMPLEMENT(NewPVPFirstBloodListener);

/////////////// Listener ///////////////

void NewPVPFirstBloodListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPFirstBlood, Sexy::MakeDelegate(*this, &NewPVPFirstBloodListener::onFirstBlood));
	NeedRemoveListener = true;
}

int NewPVPFirstBloodListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPFirstBloodListener::onFirstBlood()
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>() && NewPVPUtils::IsPlayingNewPVP())
		CounterAdd();
}

/////////////// Reflection ///////////////

void NewPVPFirstBloodListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPFirstBloodListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPFirstBloodListener);

}
