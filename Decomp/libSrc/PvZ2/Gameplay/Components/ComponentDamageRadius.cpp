//
//  ComponentDamageRadius.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ComponentDamageRadius.h"

#include "ComponentRadiusBurst.h"
void ComponentDamageRadius::StartPulse()
{
	 ComponentRadiusBurst::calculateTimeForNextPropigate();
}

#include "ComponentRadiusBurst.h"
#include "ReflectionBuilder.h"
void ComponentDamageRadius::beginCoolDown()
{
	 ComponentRadiusBurst::pausePropagation();
}

RT_CLASS_IMPLEMENT(ComponentDamageRadius);

void ComponentDamageRadius::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ComponentDamageRadiusProps);
		REFLECTION_CLASSBUILDER_FIELD(Point, ShakeBoard);
		REFLECTION_CLASSBUILDER_FIELD(DamageInfoProps, DamageProps);
	REFLECTION_CLASSBUILDER_END(ComponentDamageRadiusProps);

	REFLECTION_CLASSBUILDER_BEGIN(ComponentDamageRadius);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ComponentRadiusBurst);

		REFLECTION_CLASSBUILDER_FIELD(ComponentDamageRadiusProps, m_damage_props);
	REFLECTION_CLASSBUILDER_END(ComponentDamageRadius);
}
