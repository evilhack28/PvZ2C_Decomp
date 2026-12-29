//
//  NoviceSevenDaysTaskUnlockWorldWithCheckListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "ProfileUtils.h"
#include "ProfileMgr.h"
#include "LawnApp.h"
#include "WorldMap.h"
#include "UniverseMap.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskUnlockWorldWithCheckListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskUnlockWorldWithCheckListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	ProfileMgr::GetInstance().GetCurrentProfile();
	if (i_task->TaskConfig)
	{
		NoviceSevenDaysTaskWorldLevelData* data = i_task->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
		if (data)
		{
			int num = 0;
			for (size_t i = 0; i < data->WorldNameList.size(); i++)
			{
				if (ProfileUtils::IsWorldUnlocked(data->WorldNameList[i], ProfileMgr::GetInstance().GetCurrentProfile()))
					num++;
			}
			if (data->Counter <= num)
			{
				CounterSet(num);
				return;
			}
			gMessageRouter->Subscribe(&Message::PurchaseWorld, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskUnlockWorldWithCheckListener::OnPurchaseWorld));
			NeedRemoveListener = true;
		}
	}
}

int NoviceSevenDaysTaskUnlockWorldWithCheckListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt15", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gLawnApp->GetWorldMap()->GetUniverseMap()->TransitionToUniverse(false);
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskUnlockWorldWithCheckListener::OnPurchaseWorld(const MapEventItem* i_gateEvent)
{
	ProfileMgr::GetInstance().GetCurrentProfile();
	if (GeneralTaskPtr->TaskConfig)
	{
		NoviceSevenDaysTaskWorldLevelData* data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
		if (data)
		{
			int num = 0;
			for (size_t i = 0; i < data->WorldNameList.size(); i++)
			{
				if (ProfileUtils::IsWorldUnlocked(data->WorldNameList[i], ProfileMgr::GetInstance().GetCurrentProfile()))
					num++;
			}
			CounterSet(num);
		}
	}
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskUnlockWorldWithCheckListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskUnlockWorldWithCheckListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskUnlockWorldWithCheckListener);
}
