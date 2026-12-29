//
//  ZombieSteamStove.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSteamStove.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSteamStove);

void ZombieSteamStove::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSteamStove);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int, m_state);
		REFLECTION_CLASSBUILDER_FIELD(float, m_tempSpeed);
	REFLECTION_CLASSBUILDER_END(ZombieSteamStove);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(RaisingTemp, ZS_RAISING_TEMP);
		STATEMACHINE_BUILDER_ADDSTATE(FullTemp, ZS_FULL_TEMP);
		STATEMACHINE_BUILDER_ADDSTATE(Explode, ZS_EXPLODE);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSteamStoveProps);

void ZombieSteamStoveProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieSteamStoveProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieSteamStoveProps);
}

void ZombieSteamStove::onEndCondition(ZombieConditions i_condition)
{
}

#include "ZombieSteamStove.h"
void ZombieSteamStove::onExplodeAnimDone(const std::string& i_animLabelName)
{
	 ZombieSteamStove::findAndExplodePlant();
}
