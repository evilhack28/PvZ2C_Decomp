//
//  NewPVPAddZombieInSingleLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "ZombieType.h"
#include "ZombiePropertySheet.h"
#include "gameNetWork/NetworkData.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "NewPVPUtils.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NewPVPAddZombieInSingleLevelListener);

/////////////// Listener ///////////////

void NewPVPAddZombieInSingleLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPAddZombie, Sexy::MakeDelegate(*this, &NewPVPAddZombieInSingleLevelListener::onZombieAdded));
	gMessageRouter->Subscribe(&Message::LevelLoadComplete, Sexy::MakeDelegate(*this, &NewPVPAddZombieInSingleLevelListener::onLevelLoadComplete));
	NeedRemoveListener = true;
}

int NewPVPAddZombieInSingleLevelListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPAddZombieInSingleLevelListener::onZombieAdded(NewPVPAddZombieMessageData* i_data)
{
	if (GeneralTaskPtr->TaskConfig)
	{
		NewPVPTaskData* data = GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>();
		if (data && NewPVPUtils::IsPlayingNewPVP())
		{
			if (data->NeedGargantuar)
			{
				ZombieTypePtr type = gZombieTypeMgr->GetTypeFromTypeName(ServerZombieID(i_data->Type).ToString());
				if (type->GetProps()->SizeType != ZOMBIE_SIZE_BIG)
					return;
			}
			if (!(data->NeedZombieInSpeedUp && !i_data->IsInSpeedUp) && !(data->NeedZombieInHP && !i_data->IsInHP) && !(data->NeedZombieInImmune && !i_data->IsInImmune) && !(data->NeedZombieInUpgrade && !i_data->IsInSpeedUp && !i_data->IsInHP && !i_data->IsInImmune))
				counterAddInSingleLevel();
		}
	}
}

void NewPVPAddZombieInSingleLevelListener::onLevelLoadComplete()
{
	conterSetInSingleLevel(0);
}

void NewPVPAddZombieInSingleLevelListener::counterAddInSingleLevel(int i_num)
{
	if (GeneralTaskPtr)
	{
		NewPVPTask* task = GeneralTaskPtr->Cast<NewPVPTask>();
		task->TaskProgressInSingleLevel += i_num;
		NewPVPTaskData* data = NULL;
		if (GeneralTaskPtr->TaskConfig)
			data = GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>();
		if (task->TaskProgressInSingleLevel >= data->CounterInSingleLevel)
		{
			CounterAdd();
			conterSetInSingleLevel(0);
		}
	}
}

void NewPVPAddZombieInSingleLevelListener::conterSetInSingleLevel(int i_num)
{
	if (GeneralTaskPtr)
		GeneralTaskPtr->Cast<NewPVPTask>()->TaskProgressInSingleLevel = i_num;
}

/////////////// Reflection ///////////////

void NewPVPAddZombieInSingleLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPAddZombieInSingleLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPAddZombieInSingleLevelListener);

}
