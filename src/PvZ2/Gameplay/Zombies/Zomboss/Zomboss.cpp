//
//  Zomboss.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Zomboss.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombossProps);

void ZombossProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombossProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, ZombossStageCount);
	REFLECTION_CLASSBUILDER_END(ZombossProps);
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(Zomboss);

void Zomboss::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Zomboss);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

	REFLECTION_CLASSBUILDER_END(Zomboss);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Intro, Zomboss_Intro);
		STATEMACHINE_BUILDER_ADDSTATE(ChangeStage, Zomboss_ChangeStage);
		STATEMACHINE_BUILDER_ADDSTATE(Epilogue, Zomboss_Epilogue);
		STATEMACHINE_BUILDER_ADDSTATE(Death, Zomboss_Death);
		STATEMACHINE_BUILDER_ADDSTATE(None, Zomboss_None);
	STATEMACHINE_BUILDER_END();
}

void Zomboss::chooseDeathState(const DamageInfo& i_deathBlow)
{
}

bool Zomboss::CanBeMowed() const
{
	return false;
}

bool Zomboss::CanBeFlickedOff() const
{
	return false;
}
