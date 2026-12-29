//
//  PoolBoardUDWater.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "PoolDaylightStage.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(PoolBoardUDWater);

void PoolBoardUDWater::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PoolBoardUDWater);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardRegion);

	REFLECTION_CLASSBUILDER_END(PoolBoardUDWater);
}

void PoolBoardUDWater::SetSplashHorizontalMinDistances(float i_leftSplashMinDistance, float i_rightSplashMinDistance)
{
	m_leftSplashMinDistance = i_leftSplashMinDistance;
	m_rightSplashMinDistance = i_rightSplashMinDistance;
}
