//
//  WorldMap_CardPickBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "WorldMap_CardGameBottomBar.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(WorldMap_CardPickBank);

void WorldMap_CardPickBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_CardPickBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(WorldMap_CardPickBank);
}
