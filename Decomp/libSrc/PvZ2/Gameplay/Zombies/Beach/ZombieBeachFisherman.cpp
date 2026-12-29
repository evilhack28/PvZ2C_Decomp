//
//  ZombieBeachFisherman.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachFisherman.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBeachFisherman);

void ZombieBeachFisherman::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBeachFisherman);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<FishHookProjectile>, m_hook);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_targetPos);
	REFLECTION_CLASSBUILDER_END(ZombieBeachFisherman);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanIntro, ZS_FISHERMAN_FishermanIntro);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanIdle, ZS_FISHERMAN_FishermanIdle);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanCast, ZS_FISHERMAN_FishermanCast);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanWait, ZS_FISHERMAN_FishermanWait);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanReel, ZS_FISHERMAN_FishermanReel);
		STATEMACHINE_BUILDER_ADDSTATE(FishermanAttackAdjacent, ZS_FISHERMAN_FishermanAttackAdjacent);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBeachFishermanProps);

void ZombieBeachFishermanProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBeachFishermanProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieBeachFishermanProps);
}

bool ZombieBeachFisherman::ShouldDrawShadow() const
{
	return false;
}

void ZombieBeachFishermanProps::Validate() const
{
}

void ZombieBeachFisherman::onEnterState_FishermanIdle(ZombieState i_state)
{
	GetAnimRig()->PlayStreetIdle();
}
