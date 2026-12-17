//
//  ZombieEightiesPunk.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesPunk.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEightiesPunk);

void ZombieEightiesPunk::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEightiesPunk);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(float, m_nextPushTime);
	REFLECTION_CLASSBUILDER_END(ZombieEightiesPunk);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Push, ZS_PUNK_Push);
		STATEMACHINE_BUILDER_ADDSTATE(Kick_Damage_Target, ZS_PUNK_Kick_Damage_Target);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieEightiesPunkProps);

void ZombieEightiesPunkProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieEightiesPunkProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(std::string, JamStyle);
		REFLECTION_CLASSBUILDER_FIELD(PlantRestrictionSet, PlantsToKickInsteadOfPush);
	REFLECTION_CLASSBUILDER_END(ZombieEightiesPunkProps);
}

void ZombieEightiesPunk::onPlaceOnBoard()
{
	Zombie::onPlaceOnBoard();
	m_isAStreetZombie = false;
}
