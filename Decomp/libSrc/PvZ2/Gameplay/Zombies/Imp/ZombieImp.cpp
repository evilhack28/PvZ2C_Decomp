//
//  ZombieImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieImp.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieImp);

void ZombieImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(float, m_fallVelocity);
		REFLECTION_CLASSBUILDER_FIELD(std::string, m_ashAnim);
	REFLECTION_CLASSBUILDER_END(ZombieImp);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(ImpFlying, ZS_I_Flying);
		STATEMACHINE_BUILDER_ADDSTATE(ImpLanding, ZS_I_Landing);
		STATEMACHINE_BUILDER_ADDSTATE(ImpHitHead, ZS_I_HitHead);
		STATEMACHINE_BUILDER_ADDSTATE(ImpFalling, ZS_I_Falling);
		STATEMACHINE_BUILDER_ADDSTATE(ImpGettingUp, ZS_I_GettingUp);
	STATEMACHINE_BUILDER_END();
}

float ZombieImp::GetAmberScale()
{
	return 0.53f;
}

int ZombieImp::CalcProgressMeterHitpoints() const
{
	return false;
}
