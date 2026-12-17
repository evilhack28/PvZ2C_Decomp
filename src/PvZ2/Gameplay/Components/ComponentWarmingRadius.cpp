//
//  ComponentWarmingRadius.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ComponentWarmingRadius.h"

#include "ComponentRadiusBurst.h"
#include "ReflectionBuilder.h"
void ComponentWarmingRadius::beginCoolDown()
{
	 ComponentRadiusBurst::calculateTimeForNextPropigate();
}

RT_CLASS_IMPLEMENT(ComponentWarmingRadius);

void ComponentWarmingRadius::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ComponentWarmingRadiusProps);
		REFLECTION_CLASSBUILDER_FIELD(float, PulseInitialDelay);
	REFLECTION_CLASSBUILDER_END(ComponentWarmingRadiusProps);

	REFLECTION_CLASSBUILDER_BEGIN(ComponentWarmingRadius);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ComponentRadiusBurst);

		REFLECTION_CLASSBUILDER_FIELD(ComponentWarmingRadiusProps, m_warming_props);
	REFLECTION_CLASSBUILDER_END(ComponentWarmingRadius);
}
