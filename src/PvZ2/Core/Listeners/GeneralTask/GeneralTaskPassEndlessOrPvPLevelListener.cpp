//
//  GeneralTaskPassEndlessOrPvPLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "NewPVPUtils.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPassEndlessOrPvPLevelListener);

/////////////// Listener ///////////////

void GeneralTaskPassEndlessOrPvPLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::FinishEndlessLevel, Sexy::MakeDelegate(*this, &GeneralTaskPassEndlessOrPvPLevelListener::onFinishEndlessLevel));
	gMessageRouter->Subscribe(&Message::NewPVPPassLevel, Sexy::MakeDelegate(*this, &GeneralTaskPassEndlessOrPvPLevelListener::onPassLevel));
	NeedRemoveListener = true;
}

void GeneralTaskPassEndlessOrPvPLevelListener::onFinishEndlessLevel(bool i_isWin)
{
	if (i_isWin)
		CounterAdd();
}

void GeneralTaskPassEndlessOrPvPLevelListener::onPassLevel(bool i_isWin, bool i_isFullHitpoints, int i_curRound)
{
	if (NewPVPUtils::IsPlayingNewPVP())
	{
		if (i_isWin)
			CounterAdd();
	}
}

/////////////// Reflection ///////////////

void GeneralTaskPassEndlessOrPvPLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPassEndlessOrPvPLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPassEndlessOrPvPLevelListener);

}
