//
//  GeneralTaskSetDangerRoomMaxLevelWithCheckListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "PlayerInfo.h"
#include "QuickJumpUtil.h"
#include "ProfileUtils.h"
#include "ProfileMgr.h"
#include "DangerRoomManager.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskSetDangerRoomMaxLevelWithCheckListener);

/////////////// Listener ///////////////

void GeneralTaskSetDangerRoomMaxLevelWithCheckListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	if (gDangerRoomMgr->GetMaxLevel() >= GeneralTaskPtr->TaskConfig->Counter)
	{
		CounterSet(GeneralTaskPtr->TaskConfig->Counter);
		NeedRemoveListener = false;
		return;
	}
	gMessageRouter->Subscribe(&Message::SetDangerRoomMaxLevel, Sexy::MakeDelegate(*this, &GeneralTaskSetDangerRoomMaxLevelWithCheckListener::OnSetDangerRoomMaxLevel));
	NeedRemoveListener = true;
}

int GeneralTaskSetDangerRoomMaxLevelWithCheckListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt13", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gQuickJumpUtil->ShowEndLess();
		return 1;
	}
	return 0;
}

void GeneralTaskSetDangerRoomMaxLevelWithCheckListener::OnSetDangerRoomMaxLevel(int level)
{
	if (level > GeneralTaskPtr->TaskProgress || level >= GeneralTaskPtr->TaskConfig->Counter)
		CounterSet(level);
}

/////////////// Reflection ///////////////

void GeneralTaskSetDangerRoomMaxLevelWithCheckListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskSetDangerRoomMaxLevelWithCheckListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskSetDangerRoomMaxLevelWithCheckListener);

}
