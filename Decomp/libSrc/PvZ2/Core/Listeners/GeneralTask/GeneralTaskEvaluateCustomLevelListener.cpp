//
//  GeneralTaskEvaluateCustomLevelListener.cpp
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

RT_CLASS_IMPLEMENT(GeneralTaskEvaluateCustomLevelListener);

/////////////// Listener ///////////////

void GeneralTaskEvaluateCustomLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::EvaluateCustomLevel, Sexy::MakeDelegate(*this, &GeneralTaskEvaluateCustomLevelListener::onEvaluateCustomLevel));
	NeedRemoveListener = true;
}

void GeneralTaskEvaluateCustomLevelListener::onEvaluateCustomLevel(bool i_like)
{
	CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskEvaluateCustomLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskEvaluateCustomLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskEvaluateCustomLevelListener);

}
