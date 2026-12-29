//
//  NewPVPPassLevelListener.cpp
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

RT_CLASS_IMPLEMENT(NewPVPPassLevelListener);

/////////////// Listener ///////////////

void NewPVPPassLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPPassLevel, Sexy::MakeDelegate(*this, &NewPVPPassLevelListener::onPassLevel));
	NeedRemoveListener = true;
}

int NewPVPPassLevelListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPPassLevelListener::onPassLevel(bool i_isWin, bool i_isFullHitpoints, int i_curRound)
{
	NewPVPTaskData* data = NULL;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>();
	BattleOrderTaskData* battleOrder = NULL;
	if (GeneralTaskPtr->TaskConfig)
		battleOrder = GeneralTaskPtr->TaskConfig->Cast<BattleOrderTaskData>();
	PlantCultivateTaskData* plantCultivate = NULL;
	if (GeneralTaskPtr->TaskConfig)
		plantCultivate = GeneralTaskPtr->TaskConfig->Cast<PlantCultivateTaskData>();
	TourismOctoberTaskData* tourism = NULL;
	if (GeneralTaskPtr->TaskConfig)
		tourism = GeneralTaskPtr->TaskConfig->Cast<TourismOctoberTaskData>();
	if (data)
	{
		if (NewPVPUtils::IsPlayingNewPVP() && (unsigned char)data->NeedWin <= (unsigned char)i_isWin && (unsigned char)data->NeedFullHitpoints <= (unsigned char)i_isFullHitpoints && (i_curRound <= data->NeedRound || data->NeedRound < 1))
			CounterAdd();
	}
	else if (battleOrder)
	{
		if (NewPVPUtils::IsPlayingNewPVP() && i_isWin)
			CounterAdd();
	}
	else if (plantCultivate)
	{
		if (NewPVPUtils::IsPlayingNewPVP())
			CounterAdd();
	}
	else if (tourism && NewPVPUtils::IsPlayingNewPVP())
		CounterAdd();
}

/////////////// Reflection ///////////////

void NewPVPPassLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPPassLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPPassLevelListener);

}
