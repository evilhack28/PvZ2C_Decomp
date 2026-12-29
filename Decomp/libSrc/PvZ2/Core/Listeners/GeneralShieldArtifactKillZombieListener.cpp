//
//  GeneralShieldArtifactKillZombieListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "Plant.h"
#include "Zombie.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "GameEventMgr.h"
#include "PVZ1ModeUtils.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralShieldArtifactKillZombieListener);

/////////////// Listener ///////////////

void GeneralShieldArtifactKillZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ShieldArtifactKillZombie, Sexy::MakeDelegate(*this, &GeneralShieldArtifactKillZombieListener::onShieldArtifactKillZombie));
	NeedRemoveListener = true;
}

void GeneralShieldArtifactKillZombieListener::onShieldArtifactKillZombie(Zombie* i_zombie)
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<PvZ1AchievementData>() && PVZ1ModeUtils::IsPlayingPVZ1Level())
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralShieldArtifactKillZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralShieldArtifactKillZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralShieldArtifactKillZombieListener);
}
