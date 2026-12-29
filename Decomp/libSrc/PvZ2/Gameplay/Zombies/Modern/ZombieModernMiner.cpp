//
//  ZombieModernMiner.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernMiner.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernMiner);

void ZombieModernMiner::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernMiner);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int, m_state);
		REFLECTION_CLASSBUILDER_FIELD(double, m_elapsedTime);
	REFLECTION_CLASSBUILDER_END(ZombieModernMiner);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(MinerAboveground, ZS_MINER_Aboveground);
		STATEMACHINE_BUILDER_ADDSTATE(MinerUnderground, ZS_MINER_Underground);
		STATEMACHINE_BUILDER_ADDSTATE(MinerDropTool, ZS_MINER_DropTool);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieModernMinerProps);

void ZombieModernMinerProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieModernMinerProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, ExtraSpeed);
	REFLECTION_CLASSBUILDER_END(ZombieModernMinerProps);
}

bool ZombieModernMiner::canBeDamagedByAttack(Plant* i_instigator, DamageTypeFlags i_damageFlags)
{
	return false;
}
