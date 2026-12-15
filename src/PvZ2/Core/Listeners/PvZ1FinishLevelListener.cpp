//
//  PvZ1FinishLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "GeneralTaskConfig.h"
#include "PVZ1ModeUtils.h"
#include "UISpacetimeEnergy.h"
#include "UIWidget.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void PvZ1FinishLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &PvZ1FinishLevelListener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PvZ1FinishLevelListener);

void PvZ1FinishLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PvZ1FinishLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(PvZ1FinishLevelListener);
}
