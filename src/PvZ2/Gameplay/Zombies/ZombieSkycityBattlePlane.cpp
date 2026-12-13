//
//  ZombieSkycityBattlePlane.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSkycityBattlePlane.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSkycityBattlePlane);

void ZombieSkycityBattlePlane::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSkycityBattlePlane);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bPlayingZombieDie);
		REFLECTION_CLASSBUILDER_FIELD(float, m_zombieHP);
		REFLECTION_CLASSBUILDER_FIELD(Effect_Barrage, m_barrage);
	REFLECTION_CLASSBUILDER_END(ZombieSkycityBattlePlane);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FlyOut, ZS_BattlePlane_FlyOut);
		STATEMACHINE_BUILDER_ADDSTATE(FlyIn, ZS_BattlePlane_FlyIn);
		STATEMACHINE_BUILDER_ADDSTATE(Slide, ZS_BattlePlane_Slide);
		STATEMACHINE_BUILDER_ADDSTATE(Hit, ZS_BattlePlane_Hit);
		STATEMACHINE_BUILDER_ADDSTATE(ZombieDie, ZS_BattlePlane_ZombieDie);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSkycityBattlePlaneProps);

void ZombieSkycityBattlePlaneProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSkycityBattlePlaneProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieTargetProps);

	REFLECTION_CLASSBUILDER_END(ZombieSkycityBattlePlaneProps);
}

#include "Zombie.h"
class   BoardEntity* ZombieSkycityBattlePlane::findTarget()
{
	return Zombie::findTarget();
}
