//
//  PoolBoardRegionDeepWater.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "PoolDaylightStage.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(PoolBoardRegionDeepWater);

void PoolBoardRegionDeepWater::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PoolBoardRegionDeepWater);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardRegion);

	REFLECTION_CLASSBUILDER_END(PoolBoardRegionDeepWater);
}
