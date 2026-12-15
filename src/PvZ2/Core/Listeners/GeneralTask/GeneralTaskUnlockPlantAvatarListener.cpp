//
//  GeneralTaskUnlockPlantAvatarListener.cpp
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

RT_CLASS_IMPLEMENT(GeneralTaskUnlockPlantAvatarListener);

/////////////// Listener ///////////////

GeneralTaskUnlockPlantAvatarListener::GeneralTaskUnlockPlantAvatarListener()
{
}

GeneralTaskUnlockPlantAvatarListener::~GeneralTaskUnlockPlantAvatarListener()
{
	RemoveListener();
}

void GeneralTaskUnlockPlantAvatarListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::UnlockPlantAvatar, Sexy::MakeDelegate(*this, &GeneralTaskUnlockPlantAvatarListener::onRefreshTaskInfo));
	NeedRemoveListener = true;
}

void GeneralTaskUnlockPlantAvatarListener::onRefreshTaskInfo()
{
	CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralTaskUnlockPlantAvatarListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskUnlockPlantAvatarListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskUnlockPlantAvatarListener);

}
