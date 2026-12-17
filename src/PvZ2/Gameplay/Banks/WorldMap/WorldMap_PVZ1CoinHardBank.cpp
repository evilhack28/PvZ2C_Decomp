//
//  WorldMap_PVZ1CoinHardBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "WorldMap_PVZ1CoinBank.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(WorldMap_PVZ1CoinHardBank);

void WorldMap_PVZ1CoinHardBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_PVZ1CoinHardBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(WorldMap_PVZ1CoinBank);

	REFLECTION_CLASSBUILDER_END(WorldMap_PVZ1CoinHardBank);
}
