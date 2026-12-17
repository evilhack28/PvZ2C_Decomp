//
//  GridSquareCoveringFlame.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "GridSquareCoveringFlame.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridSquareCoveringFlame);

void GridSquareCoveringFlame::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridSquareCoveringFlame);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(Point, m_gridLocation);
	REFLECTION_CLASSBUILDER_END(GridSquareCoveringFlame);
}
