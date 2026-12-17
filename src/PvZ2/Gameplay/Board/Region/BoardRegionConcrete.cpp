//
//  BoardRegionConcrete.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "NewPVPGame.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BoardRegionConcrete);

void BoardRegionConcrete::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BoardRegionConcrete);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardRegion);

	REFLECTION_CLASSBUILDER_END(BoardRegionConcrete);
}
