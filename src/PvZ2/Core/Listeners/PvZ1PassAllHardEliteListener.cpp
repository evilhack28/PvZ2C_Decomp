//
//  PvZ1PassAllHardEliteListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "PVZ1ModeUtils.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void PvZ1PassAllHardEliteListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PvZ1FinishLevel, Sexy::MakeDelegate(*this, &PvZ1PassAllHardEliteListener::onPvZ1FinishLevel));
	NeedRemoveListener = true;
}

static bool IsStageAllElite(const int& stage, const std::vector<PvZ1LevelCompleteInfo>& infos)
{
	std::vector<int> levels;
	for (size_t j = 0; j < infos.size(); j++)
	{
		if (infos[j].CurrentStage == stage && infos[j].BeatEliteZombie)
		{
			if (std::find(levels.begin(), levels.end(), infos[j].LevelIndex) == levels.end())
				levels.push_back(infos[j].LevelIndex);
		}
	}
	return levels.size() >= (size_t)PVZ1ModeUtils::GetPvz1HardEliteLevelNumber();
}

void PvZ1PassAllHardEliteListener::onPvZ1FinishLevel(int levelNodeID, bool isHard)
{
	if (PVZ1ModeUtils::IsPlayingPVZ1Level() && isHard)
	{
		std::vector<PvZ1LevelCompleteInfo> infos = ProfileMgr::GetInstance().GetCurrentProfile()->GetPvZ1HardLevelFinishInfoForAchievement();
		std::vector<int> stages;
		for (size_t i = 0; i < infos.size(); i++)
		{
			if (std::find(stages.begin(), stages.end(), infos[i].CurrentStage) == stages.end())
				stages.push_back(infos[i].CurrentStage);
		}
		int count = 0;
		for (size_t i = 0; i < stages.size(); i++)
		{
			if (IsStageAllElite(stages[i], infos))
				count++;
		}
		CounterSet(count);
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PvZ1PassAllHardEliteListener);

void PvZ1PassAllHardEliteListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PvZ1PassAllHardEliteListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(PvZ1PassAllHardEliteListener);
}
