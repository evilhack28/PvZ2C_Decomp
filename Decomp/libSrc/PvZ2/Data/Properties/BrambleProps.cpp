//
//  BrambleProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "Plant_Bramble.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BrambleProps);

void BrambleProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BrambleProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

	REFLECTION_CLASSBUILDER_END(BrambleProps);
}
