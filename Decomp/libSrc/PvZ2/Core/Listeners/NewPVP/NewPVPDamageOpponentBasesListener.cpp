//
//  NewPVPDamageOpponentBasesListener.cpp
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

RT_CLASS_IMPLEMENT(NewPVPDamageOpponentBasesListener);

/////////////// Listener ///////////////

void NewPVPDamageOpponentBasesListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::NewPVPDamageOpponentBases, Sexy::MakeDelegate(*this, &NewPVPDamageOpponentBasesListener::onDamageTaken));
	NeedRemoveListener = true;
}

int NewPVPDamageOpponentBasesListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowNewPVP();
		return 1;
	}
	return 0;
}

void NewPVPDamageOpponentBasesListener::onDamageTaken(float i_damagePoints)
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<NewPVPTaskData>() && NewPVPUtils::IsPlayingNewPVP())
		CounterAdd(i_damagePoints);
}

/////////////// Reflection ///////////////

void NewPVPDamageOpponentBasesListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPDamageOpponentBasesListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NewPVPDamageOpponentBasesListener);

}
