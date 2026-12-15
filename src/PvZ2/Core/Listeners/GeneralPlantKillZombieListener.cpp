//
//  GeneralPlantKillZombieListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "Plant.h"
#include "Zombie.h"
#include "DamageInfo.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "GameEventMgr.h"
#include "PVZ1ModeUtils.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralPlantKillZombieListener);

/////////////// Listener ///////////////

void GeneralPlantKillZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ZombieDied, Sexy::MakeDelegate(*this, &GeneralPlantKillZombieListener::onZombieDied));
	NeedRemoveListener = true;
}

/////////////// Reflection ///////////////

void GeneralPlantKillZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralPlantKillZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralPlantKillZombieListener);
}
