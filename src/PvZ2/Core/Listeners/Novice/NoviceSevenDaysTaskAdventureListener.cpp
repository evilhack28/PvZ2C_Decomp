//
//  NoviceSevenDaysTaskAdventureListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "QuickJumpUtil.h"
#include "WorldMapUtils.h"
#include "WorldData.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

bool GetSecondWorldLevelCompleted(int);

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskAdventureListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskAdventureListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::FinishPlantAdventure, Sexy::MakeDelegate(*this, &NoviceSevenDaysTaskAdventureListener::onPlantAdventureFinish));
	NeedRemoveListener = true;
}

int NoviceSevenDaysTaskAdventureListener::JumpToTargetTask()
{
	if (GetSecondWorldLevelCompleted(1))
	{
		gQuickJumpUtil->ShowAdventure();
		return 1;
	}
	return 0;
}

void NoviceSevenDaysTaskAdventureListener::onPlantAdventureFinish(int i_worldId)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	WorldDataManager* worldData = const_cast<WorldDataManager*>(WorldMapUtils::GetWorldData());
	if (data && worldData)
	{
		std::string worldName = worldData->GetWorldNameById(i_worldId);
		if (data->WorldNameList.empty() || std::find(data->WorldNameList.begin(), data->WorldNameList.end(), worldName) != data->WorldNameList.end())
			CounterAdd();
	}
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskAdventureListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskAdventureListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskAdventureListener);
}
