//
//  ZombieJalapeno.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieJalapeno.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieJalapeno);

void ZombieJalapeno::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieJalapeno);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_explodedAtTime);
		REFLECTION_CLASSBUILDER_FIELD(int, m_lastExplosionPropagationDistance);
	REFLECTION_CLASSBUILDER_END(ZombieJalapeno);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Explode, ZS_Jalapeno_Explode);
	STATEMACHINE_BUILDER_END();
}
