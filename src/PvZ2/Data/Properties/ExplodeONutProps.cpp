//
//  ExplodeONutProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "Plant_ExplodeONut.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ExplodeONutProps);

void ExplodeONutProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ExplodeONutProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

	REFLECTION_CLASSBUILDER_END(ExplodeONutProps);
}
