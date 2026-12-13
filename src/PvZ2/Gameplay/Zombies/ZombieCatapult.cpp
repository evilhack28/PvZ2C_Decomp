//
//  ZombieCatapult.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCatapult.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCatapult);

void ZombieCatapult::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCatapult);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_ammoRemaining);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_waitTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_outOfAmmoDeath);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<ZombieConditionEntry>, m_pendingConditions);
	REFLECTION_CLASSBUILDER_END(ZombieCatapult);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(CannonWaiting, ZS_PCatapult_Waiting);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCatapultProps);

void ZombieCatapultProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCatapultProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<RtObject>, BallProjectile);
	REFLECTION_CLASSBUILDER_END(ZombieCatapultProps);
}

bool ZombieCatapult::canTargetEntityHeight(BoardEntityHeight i_entityHeight)
{
	return true;
}
