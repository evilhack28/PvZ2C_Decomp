//
//  GeneralTaskallLevelWinListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskallLevelWinListener);

/////////////// Listener ///////////////

GeneralTaskallLevelWinListener::GeneralTaskallLevelWinListener()
{
}

GeneralTaskallLevelWinListener::~GeneralTaskallLevelWinListener()
{
	RemoveListener();
}

void GeneralTaskallLevelWinListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::FinishEndlessLevel, Sexy::MakeDelegate(*this, &GeneralTaskallLevelWinListener::onFinishEndlessLevel));
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskallLevelWinListener::onLevelEnded));
	NeedRemoveListener = true;
}

void GeneralTaskallLevelWinListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (i_defTask->isWin && !i_defTask->isEndless)
		CounterAdd();
}

void GeneralTaskallLevelWinListener::onFinishEndlessLevel(bool i_isWin)
{
	if (i_isWin)
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskallLevelWinListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskallLevelWinListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskallLevelWinListener);

}
