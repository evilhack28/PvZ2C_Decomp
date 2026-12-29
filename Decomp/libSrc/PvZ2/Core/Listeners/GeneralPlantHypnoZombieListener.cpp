//
//  GeneralPlantHypnoZombieListener.cpp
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

RT_CLASS_IMPLEMENT(GeneralPlantHypnoZombieListener);

/////////////// Listener ///////////////

void GeneralPlantHypnoZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::PlantHypnoZombie, Sexy::MakeDelegate(*this, &GeneralPlantHypnoZombieListener::onPlantHypnoZombie));
	NeedRemoveListener = true;
}

/////////////// Reflection ///////////////

void GeneralPlantHypnoZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralPlantHypnoZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralPlantHypnoZombieListener);
}
