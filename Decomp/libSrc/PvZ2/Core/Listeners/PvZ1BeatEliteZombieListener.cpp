//
//  PvZ1BeatEliteZombieListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "Zombie.h"
#include "PVZ1ModeUtils.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void PvZ1BeatEliteZombieListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ZombieDied, Sexy::MakeDelegate(*this, &PvZ1BeatEliteZombieListener::onZombieDied));
	NeedRemoveListener = true;
}

void PvZ1BeatEliteZombieListener::onZombieDied(Zombie* i_zombie, const DamageInfo* i_deathBlow)
{
	if (i_zombie->IsEliteZombie() && PVZ1ModeUtils::IsPlayingPVZ1Level())
	{
		PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
		profile->PvZ1AchievementBeatEliteZombie(i_zombie->GetTypeName());
		CounterSet(profile->GetPvZ1AchievementBeatEliteZombieList().size());
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PvZ1BeatEliteZombieListener);

void PvZ1BeatEliteZombieListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PvZ1BeatEliteZombieListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(PvZ1BeatEliteZombieListener);
}
