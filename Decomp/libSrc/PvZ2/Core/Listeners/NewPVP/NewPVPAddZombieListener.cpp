//
//  NewPVPAddZombieListener.cpp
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

RT_CLASS_IMPLEMENT(NewPVPAddZombieListener);

/////////////// Listener ///////////////

void NewPVPAddZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPAddZombie, Sexy::MakeDelegate(*this, &NewPVPAddZombieListener::onZombieAdded));
	NeedRemoveListener = true;
}

int NewPVPAddZombieListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPAddZombieListener::onZombieAdded(NewPVPAddZombieMessageData* i_data)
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
				CounterAdd();
		}
	}
}

/////////////// Reflection ///////////////

void NewPVPAddZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPAddZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPAddZombieListener);

}
