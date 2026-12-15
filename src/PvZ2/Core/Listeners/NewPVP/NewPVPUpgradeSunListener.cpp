//
//  NewPVPUpgradeSunListener.cpp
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

RT_CLASS_IMPLEMENT(NewPVPUpgradeSunListener);

/////////////// Listener ///////////////

void NewPVPUpgradeSunListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPUpgradeSun, Sexy::MakeDelegate(*this, &NewPVPUpgradeSunListener::onSunUpgraded));
	NeedRemoveListener = true;
}

int NewPVPUpgradeSunListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPUpgradeSunListener::onSunUpgraded()
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>() && NewPVPUtils::IsPlayingNewPVP())
		CounterAdd();
}

/////////////// Reflection ///////////////

void NewPVPUpgradeSunListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPUpgradeSunListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPUpgradeSunListener);

}
