//
//  NoviceSevenDaysTaskChallengeLevelListener.cpp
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

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskChallengeLevelListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskChallengeLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data)
	{
		gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskChallengeLevelListener::onLevelEnded));
		NeedRemoveListener = true;
	}
}

int NoviceSevenDaysTaskChallengeLevelListener::JumpToTargetTask()
{
	if (ProfileUtils::HasCompletedLevel("egypt11", false, ProfileMgr::GetInstance().GetCurrentProfile()))
	{
		gQuickJumpUtil->ShowChallengeLevel();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskChallengeLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data && i_defTask->isChallenge && (!data->NeedWin || i_defTask->isWin) && (data->ChallengeDiffculty == -1 || data->ChallengeDiffculty == i_defTask->challengeDifficulty))
		CounterAdd();
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskChallengeLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskChallengeLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskChallengeLevelListener);
}
