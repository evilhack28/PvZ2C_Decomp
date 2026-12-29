//
//  PlantAnimRig_PowerLily.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "PlantAnimRig_PowerLily.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

PlantAnimRig_PowerLily::PlantAnimRig_PowerLily()
{
}

PlantAnimRig_PowerLily::~PlantAnimRig_PowerLily()
{
}

/////////////// Logic ///////////////

bool PlantAnimRig_PowerLily::PlayPlantFoodSpawn(AnimStoppedReflectionDelegate i_onAnimStopped)
{
	if (PlayAndStop("animation", SELECT_EXACT, i_onAnimStopped) == -1)
		return false;

	m_state = PLANTANIM_USERDEFINED;
	return true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PlantAnimRig_PowerLily);

void PlantAnimRig_PowerLily::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantAnimRig_PowerLily);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantAnimRig);

	REFLECTION_CLASSBUILDER_END(PlantAnimRig_PowerLily);
}
