//
//  GeneralKillEliteZombieListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "Zombie.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void GeneralKillEliteZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ZombieDied, Sexy::MakeDelegate(*this, &GeneralKillEliteZombieListener::onZombieDied));
	NeedRemoveListener = true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(GeneralKillEliteZombieListener);

void GeneralKillEliteZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralKillEliteZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralKillEliteZombieListener);
}
