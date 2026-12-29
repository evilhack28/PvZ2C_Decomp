//
//  PvZ1FinishWithBeatEliteAndLostPlantsListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "LawnApp.h"
#include "Board.h"
#include "LevelModule.h"
#include "TimeEnergyModule.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void PvZ1FinishWithBeatEliteAndLostPlantsListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &PvZ1FinishWithBeatEliteAndLostPlantsListener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

void PvZ1FinishWithBeatEliteAndLostPlantsListener::onPvZ1FinishLevel(int levelNodeID, bool isHard)
{
	if (isHard && gLawnApp->m_board)
	{
		TimeEnergyModule* module = gLawnApp->m_board->GetLevelModuleManager()->GetModuleByClass<TimeEnergyModule>();
		if (module && module->CheckAchievement())
			CounterAdd();
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PvZ1FinishWithBeatEliteAndLostPlantsListener);

void PvZ1FinishWithBeatEliteAndLostPlantsListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PvZ1FinishWithBeatEliteAndLostPlantsListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(PvZ1FinishWithBeatEliteAndLostPlantsListener);
}
