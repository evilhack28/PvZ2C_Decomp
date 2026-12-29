//
//  ZombieMagicBronze.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMagicBronze.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMagicBronze);

void ZombieMagicBronze::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMagicBronze);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_startPlayingPullAnimTime);
	REFLECTION_CLASSBUILDER_END(ZombieMagicBronze);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Pull, ZS_MagicBronze_Pull);
		STATEMACHINE_BUILDER_ADDSTATE(Summon, ZS_MagicBronze_Summon);
		STATEMACHINE_BUILDER_ADDSTATE(Debut, ZS_MagicBronze_Debut);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMagicBronzeProps);

void ZombieMagicBronzeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMagicBronzeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(CZombieSummonDataPool, ZombieSummonDataPool);
	REFLECTION_CLASSBUILDER_END(ZombieMagicBronzeProps);
}

ZombieParticle* ZombieMagicBronze::DropArm()
{
	return NULL;
}

#include "Zombie.h"
void ZombieMagicBronze::onUpdate()
{
	 Zombie::onUpdate();
}

#include "Zombie.h"
void ZombieMagicBronze::onDestroy()
{
	 Zombie::onDestroy();
}
