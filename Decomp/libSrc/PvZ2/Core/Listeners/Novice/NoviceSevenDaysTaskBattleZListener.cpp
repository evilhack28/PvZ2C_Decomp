//
//  NoviceSevenDaysTaskBattleZListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "QuickJumpUtil.h"
#include "ProfileUtils.h"
#include "ProfileMgr.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskBattleZListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskBattleZListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskBattleZListener::onLevelEnded));
	NeedRemoveListener = true;
}

int NoviceSevenDaysTaskBattleZListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt12", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gQuickJumpUtil->ShowBattleZ();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskBattleZListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	if (GeneralTaskPtr->TaskConfig)
	{
		NoviceSevenDaysTaskWorldLevelData* data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
		if (data && i_defTask->isBattleZ && (!data->NeedWin || i_defTask->isWin))
			CounterAdd();
	}
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskBattleZListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskBattleZListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskBattleZListener);
}
