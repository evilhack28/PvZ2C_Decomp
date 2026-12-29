//
//  ZombieGentleman.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGentleman.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieGentleman);

void ZombieGentleman::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGentleman);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_jumpTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_bHasUmbrella);
	REFLECTION_CLASSBUILDER_END(ZombieGentleman);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(RushPre, ZS_Ski_RushPre);
		STATEMACHINE_BUILDER_ADDSTATE(RushSpeed, ZS_Ski_RushSpeed);
		STATEMACHINE_BUILDER_ADDSTATE(RushStop, ZS_Ski_RushStop);
		STATEMACHINE_BUILDER_ADDSTATE(UpGrade, ZS_Ski_UpGrade);
		STATEMACHINE_BUILDER_ADDSTATE(FlyJump, ZS_Ski_FlyJump);
		STATEMACHINE_BUILDER_ADDSTATE(FlyDrop, ZS_Ski_FlyDrop);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieGentlemanProps);

void ZombieGentlemanProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGentlemanProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, ViewDistance);
	REFLECTION_CLASSBUILDER_END(ZombieGentlemanProps);
}

void ZombieGentleman::onZombieTossDrop(Zombie* i_zombie)
{
}

#include "Zombie.h"
void ZombieGentleman::onUpdate()
{
	 Zombie::onUpdate();
}
