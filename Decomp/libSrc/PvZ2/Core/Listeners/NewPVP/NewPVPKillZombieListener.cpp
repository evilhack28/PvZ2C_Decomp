//
//  NewPVPKillZombieListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "Zombie.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "NewPVPUtils.h"
#include "QuickJumpUtil.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NewPVPKillZombieListener);

/////////////// Listener ///////////////

void NewPVPKillZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ZombieDied, Sexy::MakeDelegate(*this, &NewPVPKillZombieListener::onZombieDied));
	NeedRemoveListener = true;
}

int NewPVPKillZombieListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPKillZombieListener::onZombieDied(Zombie* i_zombie, const DamageInfo* i_deathBlow)
{
	if (GeneralTaskPtr->TaskConfig)
	{
		if (GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>() && NewPVPUtils::IsPlayingNewPVP())
		{
			if (NewPVPUtils::IsOppoentRegion(Sexy::Point(i_zombie->CalcColumnPosition(), i_zombie->CalcRowPosition())))
				CounterAdd();
		}
	}
}

/////////////// Reflection ///////////////

void NewPVPKillZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPKillZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPKillZombieListener);

}
