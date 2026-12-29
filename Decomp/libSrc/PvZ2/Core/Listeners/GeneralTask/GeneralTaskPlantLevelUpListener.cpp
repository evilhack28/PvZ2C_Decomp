//
//  GeneralTaskPlantLevelUpListener.cpp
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
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskPlantLevelUpListener);

/////////////// Listener ///////////////

void GeneralTaskPlantLevelUpListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PlantLevelUp, Sexy::MakeDelegate(*this, &GeneralTaskPlantLevelUpListener::OnPlantLevelUp));
	NeedRemoveListener = true;
}

int GeneralTaskPlantLevelUpListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt7", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gQuickJumpUtil->ShowPlantLevelUp();
		return 1;
	}
	return 0;
}

void GeneralTaskPlantLevelUpListener::OnPlantLevelUp()
{
	CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskPlantLevelUpListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskPlantLevelUpListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskPlantLevelUpListener);

}
