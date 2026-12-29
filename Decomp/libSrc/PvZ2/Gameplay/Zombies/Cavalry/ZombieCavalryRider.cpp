//
//  ZombieCavalryRider.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCavalryRider.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCavalryRider);

void ZombieCavalryRider::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCavalryRider);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieBasic);

		REFLECTION_CLASSBUILDER_FIELD(float, m_fallVelocity);
	REFLECTION_CLASSBUILDER_END(ZombieCavalryRider);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(CavalryRiderFlying, ZS_CR_Flying);
		STATEMACHINE_BUILDER_ADDSTATE(CavalryRiderLanding, ZS_CR_Landing);
		STATEMACHINE_BUILDER_ADDSTATE(CavalryRiderHitHead, ZS_CR_HitHead);
		STATEMACHINE_BUILDER_ADDSTATE(CavalryRiderFalling, ZS_CR_Falling);
	STATEMACHINE_BUILDER_END();
}

int ZombieCavalryRider::CalcProgressMeterHitpoints() const
{
	return false;
}
