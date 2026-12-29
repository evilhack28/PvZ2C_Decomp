//
//  BoardEntity_Football.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "SoccerGameModule.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BoardEntity_Football);

void BoardEntity_Football::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BoardEntity_Football);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(float, m_flightTime);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Effect_PopAnim>, m_football);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Plant>, m_shooter);
	REFLECTION_CLASSBUILDER_END(BoardEntity_Football);
}
