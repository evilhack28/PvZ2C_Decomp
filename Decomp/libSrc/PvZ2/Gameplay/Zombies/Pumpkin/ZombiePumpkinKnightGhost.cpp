//
//  ZombiePumpkinKnightGhost.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePumpkinKnightGhost.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePumpkinKnightGhost);

void ZombiePumpkinKnightGhost::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePumpkinKnightGhost);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<BoardEntity>, m_owner);
		REFLECTION_CLASSBUILDER_FIELD(Rect, m_manifestRect);
	REFLECTION_CLASSBUILDER_END(ZombiePumpkinKnightGhost);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Float, ZS_PUMPKIN_KNIGHT_GHOST_Float);
		STATEMACHINE_BUILDER_ADDSTATE(Explode, ZS_PUMPKIN_KNIGHT_GHOST_Explode);
	STATEMACHINE_BUILDER_END();
}

bool ZombiePumpkinKnightGhost::moveToDestination(const float i_destX, const float i_destY)
{
	return true;
}

void ZombiePumpkinKnightGhost::onZombieInitialize()
{
}

#include "Zombie.h"
void ZombiePumpkinKnightGhost::onDestroy()
{
	 Zombie::onDestroy();
}
