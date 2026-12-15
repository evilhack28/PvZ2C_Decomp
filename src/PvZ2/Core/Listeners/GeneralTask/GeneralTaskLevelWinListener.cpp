//
//  GeneralTaskLevelWinListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "CustomLevelUtils.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskLevelWinListener);

/////////////// Listener ///////////////

GeneralTaskLevelWinListener::GeneralTaskLevelWinListener()
{
}

GeneralTaskLevelWinListener::~GeneralTaskLevelWinListener()
{
	RemoveListener();
}

void GeneralTaskLevelWinListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::FinishEndlessLevel, Sexy::MakeDelegate(*this, &GeneralTaskLevelWinListener::onFinishEndlessLevel));
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskLevelWinListener::onLevelEnded));
	NeedRemoveListener = true;
}

void GeneralTaskLevelWinListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isWin && !CustomLevelUtils::IsCustomLevel() && !i_defTask->isBattleZ && !i_defTask->isEndless)
		CounterAdd();
}

void GeneralTaskLevelWinListener::onFinishEndlessLevel(bool i_isWin)
{
	if (i_isWin)
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskLevelWinListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskLevelWinListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskLevelWinListener);

}
