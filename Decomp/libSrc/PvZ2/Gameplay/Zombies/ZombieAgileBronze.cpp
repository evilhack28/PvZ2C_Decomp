//
//  ZombieAgileBronze.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAgileBronze.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAgileBronze);

void ZombieAgileBronze::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAgileBronze);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(int8, m_targetRow);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_shadowScale);
	REFLECTION_CLASSBUILDER_END(ZombieAgileBronze);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Debut, ZS_AB_Debut);
		STATEMACHINE_BUILDER_ADDSTATE(ReadyToJump, ZS_AB_ReadyToJump);
		STATEMACHINE_BUILDER_ADDSTATE(Jumping, ZS_AB_Jumping);
		STATEMACHINE_BUILDER_ADDSTATE(Landing, ZS_AB_Landing);
		STATEMACHINE_BUILDER_ADDSTATE(LandingOver, ZS_AB_LandingOver);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAgileBronzeProps);

void ZombieAgileBronzeProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAgileBronzeProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, GridWidthToJump);
	REFLECTION_CLASSBUILDER_END(ZombieAgileBronzeProps);
}

ZombieParticle* ZombieAgileBronze::DropArm()
{
	return NULL;
}
