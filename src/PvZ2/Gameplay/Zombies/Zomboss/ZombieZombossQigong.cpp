//
//  ZombieZombossQigong.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieZombossQigong.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieZombossQigong);

void ZombieZombossQigong::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieZombossQigong);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zomboss);

	REFLECTION_CLASSBUILDER_END(ZombieZombossQigong);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Fly, ZombossQigong_Fly);
		STATEMACHINE_BUILDER_ADDSTATE(Summon, ZombossQigong_Summon);
		STATEMACHINE_BUILDER_ADDSTATE(FlyIdle, ZombossQigong_FlyIdle);
		STATEMACHINE_BUILDER_ADDSTATE(Fall, ZombossQigong_Fall);
		STATEMACHINE_BUILDER_ADDSTATE(Flick, ZombossQigong_Flick);
		STATEMACHINE_BUILDER_ADDSTATE(IceBall, ZombossQigong_IceBall);
		STATEMACHINE_BUILDER_ADDSTATE(PK, ZombossQigong_PK);
		STATEMACHINE_BUILDER_ADDSTATE(Cure, ZombossQigong_Cure);
		STATEMACHINE_BUILDER_ADDSTATE(Jump, ZombossQigong_Jump);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieZombossQigongProps);

void ZombieZombossQigongProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombossQigongStage);
		REFLECTION_CLASSBUILDER_FIELD(Sexy::Rect, moveRect);
		REFLECTION_CLASSBUILDER_FIELD(CZombieSummonDataPool, ZombieSummonDataPool);
	REFLECTION_CLASSBUILDER_END(ZombossQigongStage);

	REFLECTION_CLASSBUILDER_BEGIN(ZombieZombossQigongProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombossProps);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<ZombossQigongStage>, Stages);
	REFLECTION_CLASSBUILDER_END(ZombieZombossQigongProps);
}
