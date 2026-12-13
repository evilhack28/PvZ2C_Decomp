//
//  ZombieArchmage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieArchmage.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieArchmage);

void ZombieArchmage::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieArchmage);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_nextHypnotizeTime);
	REFLECTION_CLASSBUILDER_END(ZombieArchmage);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Hypnotize, ZS_ARCHMAGE_Hypnotize);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieArchmageProps);

void ZombieArchmageProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieArchmageProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(PlantRestrictionSet, TargetablePlantTypes);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ProjectilePropertySheet>, Projectile);
	REFLECTION_CLASSBUILDER_END(ZombieArchmageProps);
}

void ZombieArchmage::onApplyCondition(ZombieConditions i_condition)
{
}

#include "Zombie.h"
void ZombieArchmage::onUpdate()
{
	 Zombie::onUpdate();
}
