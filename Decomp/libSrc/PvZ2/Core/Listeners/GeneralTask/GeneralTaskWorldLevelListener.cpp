//
//  GeneralTaskWorldLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskWorldLevelListener);

/////////////// Listener ///////////////

GeneralTaskWorldLevelListener::GeneralTaskWorldLevelListener()
{
}

GeneralTaskWorldLevelListener::~GeneralTaskWorldLevelListener()
{
	RemoveListener();
}

void GeneralTaskWorldLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	HappyVaseBreakerTaskWorldLevelData* data = NULL;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<HappyVaseBreakerTaskWorldLevelData>();
	if (data)
	{
		gMessageRouter->Subscribe(&Message::LevelEndForTask, Sexy::MakeDelegate(*this, &GeneralTaskWorldLevelListener::onLevelEnded));
		NeedRemoveListener = true;
	}
}

void GeneralTaskWorldLevelListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	HappyVaseBreakerTaskWorldLevelData* data = NULL;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<HappyVaseBreakerTaskWorldLevelData>();
	if (data)
	{
		if (data->NeedWin == i_defTask->isWin && i_defTask->isHard == data->IsHardLevel && data->IsBossLevel == i_defTask->isBoss && i_defTask->levelName == data->WorldName && (data->Level == 0 || data->Level == i_defTask->levelNumber))
			CounterAdd();
	}
}

/////////////// Reflection ///////////////

void GeneralTaskWorldLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskWorldLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskWorldLevelListener);

}
