//
//  GeneralTaskNewPlantLevelUpListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "Message.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskNewPlantLevelUpListener);

/////////////// Listener ///////////////

GeneralTaskNewPlantLevelUpListener::GeneralTaskNewPlantLevelUpListener()
{
}

GeneralTaskNewPlantLevelUpListener::~GeneralTaskNewPlantLevelUpListener()
{
	RemoveListener();
}

void GeneralTaskNewPlantLevelUpListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PlantLevelUpSuccess, Sexy::MakeDelegate(*this, &GeneralTaskNewPlantLevelUpListener::onRefreshTaskInfo));
	NeedRemoveListener = true;
}

void GeneralTaskNewPlantLevelUpListener::onRefreshTaskInfo()
{
	CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskNewPlantLevelUpListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskNewPlantLevelUpListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskNewPlantLevelUpListener);

}
