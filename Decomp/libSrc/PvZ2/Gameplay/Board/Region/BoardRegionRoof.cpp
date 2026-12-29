//
//  BoardRegionRoof.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RoofStage.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BoardRegionRoof);

void BoardRegionRoof::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BoardRegionRoof);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardRegion);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<RoofStageProperties>, m_cacheProps);
	REFLECTION_CLASSBUILDER_END(BoardRegionRoof);
}
