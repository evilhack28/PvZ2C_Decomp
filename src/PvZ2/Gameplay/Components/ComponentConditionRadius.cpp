//
//  ComponentConditionRadius.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ComponentConditionRadius.h"

#include "ComponentRadiusBurst.h"
#include "ReflectionBuilder.h"
void ComponentConditionRadius::beginCoolDown()
{
	 ComponentRadiusBurst::calculateTimeForNextPropigate();
}

RT_CLASS_IMPLEMENT(ComponentConditionRadius);

void ComponentConditionRadius::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ComponentConditionRadiusProps);
		REFLECTION_CLASSBUILDER_FIELD(float, PulseInitialDelay);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<PlantConditionEntry>, Conditions);
	REFLECTION_CLASSBUILDER_END(ComponentConditionRadiusProps);

	REFLECTION_CLASSBUILDER_BEGIN(ComponentConditionRadius);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ComponentRadiusBurst);

		REFLECTION_CLASSBUILDER_FIELD(ComponentConditionRadiusProps, m_condition_props);
	REFLECTION_CLASSBUILDER_END(ComponentConditionRadius);
}
