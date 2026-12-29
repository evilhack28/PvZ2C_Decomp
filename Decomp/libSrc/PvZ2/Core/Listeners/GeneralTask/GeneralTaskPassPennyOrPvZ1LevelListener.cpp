//
//  GeneralTaskPassPennyOrPvZ1LevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "PVZ1ModeUtils.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPassPennyOrPvZ1LevelListener);

/////////////// Listener ///////////////

void GeneralTaskPassPennyOrPvZ1LevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskPassPennyOrPvZ1LevelListener::onLevelEnded));
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &GeneralTaskPassPennyOrPvZ1LevelListener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

void GeneralTaskPassPennyOrPvZ1LevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isPennyLevel && i_defTask->isWin)
		CounterAdd();
}

void GeneralTaskPassPennyOrPvZ1LevelListener::onPvZ1FinishLevel(int levelNodeID, bool isHard)
{
	if (PVZ1ModeUtils::IsPlayingPVZ1Level())
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPassPennyOrPvZ1LevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPassPennyOrPvZ1LevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPassPennyOrPvZ1LevelListener);

}
