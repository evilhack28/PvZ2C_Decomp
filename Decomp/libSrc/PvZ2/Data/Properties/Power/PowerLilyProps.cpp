//
//  PowerLilyProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-18.
//

#include "SexyAppFramework/Common.h"

#include "PlantPropertySheet.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

PowerLilyProps::~PowerLilyProps()
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PowerLilyProps);

void PowerLilyProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PowerLilyProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

	REFLECTION_CLASSBUILDER_END(PowerLilyProps);
}
