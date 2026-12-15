//
//  GeneralTaskSetPvPLabLevelWithCheckListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "QuickJumpUtil.h"
#include "PVP/PVPManager.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskSetPvPLabLevelWithCheckListener);

/////////////// Listener ///////////////

void GeneralTaskSetPvPLabLevelWithCheckListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	if (gPVPManager->GetLabData().GetLabItemLevel(LabItem_Base) >= GeneralTaskPtr->TaskConfig->Counter)
	{
		CounterSet(GeneralTaskPtr->TaskConfig->Counter);
		NeedRemoveListener = false;
		return;
	}
	gMessageRouter->Subscribe(&Message::SetPvPLabLevel, Sexy::MakeDelegate(*this, &GeneralTaskSetPvPLabLevelWithCheckListener::OnSetPvPLabLevel));
	NeedRemoveListener = true;
}

int GeneralTaskSetPvPLabLevelWithCheckListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(2))
	{
		gQuickJumpUtil->ShowPvP();
		return 1;
	}
	return 0;
}

void GeneralTaskSetPvPLabLevelWithCheckListener::OnSetPvPLabLevel(int label, int level)
{
	if (label == LabItem_Base)
		CounterSet(level);
}

/////////////// Reflection ///////////////

void GeneralTaskSetPvPLabLevelWithCheckListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskSetPvPLabLevelWithCheckListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskSetPvPLabLevelWithCheckListener);

}
