//
//  GridSquareCoveringPoison.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "GridSquareCoveringPoison.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridSquareCoveringPoison);

void GridSquareCoveringPoison::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridSquareCoveringPoison);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GridSquareCoveringFlame);

	REFLECTION_CLASSBUILDER_END(GridSquareCoveringPoison);
}
