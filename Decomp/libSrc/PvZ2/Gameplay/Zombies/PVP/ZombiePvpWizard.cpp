//
//  ZombiePvpWizard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePvpWizard.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePvpWizard);

void ZombiePvpWizard::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePvpWizard);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_nextCastTime);
		REFLECTION_CLASSBUILDER_FIELD(float, m_skillTime);
	REFLECTION_CLASSBUILDER_END(ZombiePvpWizard);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Casting, ZS_DARKWIZARD_Casting);
		STATEMACHINE_BUILDER_ADDSTATE(BigCasting, ZS_DARKWIZARD_BigCasting);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePvpWizardProps);

void ZombiePvpWizardProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePvpWizardProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(Point, SheepOffset);
		REFLECTION_CLASSBUILDER_FIELD(PlantRestrictionSet, TargetablePlantTypes);
		REFLECTION_CLASSBUILDER_FIELD(float, SkillSpanTime);
	REFLECTION_CLASSBUILDER_END(ZombiePvpWizardProps);
}

#include "Zombie.h"
void ZombiePvpWizard::onDestroy()
{
	 Zombie::onDestroy();
}
