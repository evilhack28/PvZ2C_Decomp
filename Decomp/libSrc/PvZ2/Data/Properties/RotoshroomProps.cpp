//
//  RotoshroomProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-18.
//

#include "SexyAppFramework/Common.h"

#include "PlantPropertySheet.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(RotoshroomProps);

void RotoshroomProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(RotoshroomProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, PlantFoodProjectileCount);
		REFLECTION_CLASSBUILDER_FIELD(bool, SnapRotationToCardinals);
	REFLECTION_CLASSBUILDER_END(RotoshroomProps);
}
