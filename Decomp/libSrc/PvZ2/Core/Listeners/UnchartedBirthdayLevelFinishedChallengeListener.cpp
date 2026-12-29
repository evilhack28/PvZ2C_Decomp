//
//  UnchartedBirthdayLevelFinishedChallengeListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "GeneralTaskConfig.h"
#include "PVZ2UnchartedModeUtils.h"
#include "PVZ2UnchartedModeNetworkMgr.h"
#include "ReflectionBuilder.h"

namespace Message { void NotifyUnchartedBirthdayFinished(bool); }

/////////////// Logic ///////////////

void UnchartedBirthdayLevelFinishedChallengeListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NotifyUnchartedBirthdayFinished, Sexy::MakeDelegate(*this, &UnchartedBirthdayLevelFinishedChallengeListener::onLevelFinished));
	NeedRemoveListener = true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(UnchartedBirthdayLevelFinishedChallengeListener);

void UnchartedBirthdayLevelFinishedChallengeListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(UnchartedBirthdayLevelFinishedChallengeListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(UnchartedBirthdayLevelFinishedChallengeListener);
}
