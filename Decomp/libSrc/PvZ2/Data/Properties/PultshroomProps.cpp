//
//  PultshroomProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-18.
//

#include "SexyAppFramework/Common.h"

#include "PlantPropertySheet.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PultshroomProps);

void PultshroomProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PultshroomProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CabbagepultProps);

		REFLECTION_CLASSBUILDER_FIELD(float, MutationWaitSeconds);
		REFLECTION_CLASSBUILDER_FIELD(int, MaxArmLevels);
	REFLECTION_CLASSBUILDER_END(PultshroomProps);
}
