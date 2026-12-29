//
//  PlantAnimRig_HoyaCordata.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "Plant_HoyaCordata.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

PlantAnimRig_HoyaCordata::~PlantAnimRig_HoyaCordata()
{
}

/////////////// Logic ///////////////

std::string PlantAnimRig_HoyaCordata::getIdleAnimationName()
{
	return i_idleTag;
}

bool PlantAnimRig_HoyaCordata::playSingleAnimation(std::string i_animLabel, PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	if (PlayAndStop(i_animLabel, SELECT_EXACT, i_onAnimStopped) == -1)
		return false;

	m_plant->m_state = HOYACORDATABUFFERPLANTPLANTFOODLOOP;
	return true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PlantAnimRig_HoyaCordata);

void PlantAnimRig_HoyaCordata::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantAnimRig_HoyaCordata);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantAnimRig);

	REFLECTION_CLASSBUILDER_FIELD(std::string, i_idleTag);

	REFLECTION_CLASSBUILDER_END(PlantAnimRig_HoyaCordata);
}
