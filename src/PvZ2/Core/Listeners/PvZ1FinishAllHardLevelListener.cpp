//
//  PvZ1FinishAllHardLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "PVZ1ModeUtils.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void PvZ1FinishAllHardLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &PvZ1FinishAllHardLevelListener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

void PvZ1FinishAllHardLevelListener::onPvZ1FinishLevel(int levelNodeID, bool isHard)
{
	if (PVZ1ModeUtils::IsPlayingPVZ1Level())
	{
		PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
		for (int i = 0; i < 17; i++)
		{
			if (!profile->HasCompletedPVZ1Level(i, true))
				return;
		}
		CounterAdd();
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PvZ1FinishAllHardLevelListener);

void PvZ1FinishAllHardLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PvZ1FinishAllHardLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(PvZ1FinishAllHardLevelListener);
}
