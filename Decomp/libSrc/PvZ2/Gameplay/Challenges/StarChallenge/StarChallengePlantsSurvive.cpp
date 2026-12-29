//
//  StarChallengePlantsSurvive.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengePlantsSurvive.h"
#include "ReflectionBuilder.h"

StarChallengePlantsSurvive::StarChallengePlantsSurvive()
{
	m_plantCount = 0;
}

RT_CLASS_IMPLEMENT(StarChallengePlantsSurvive);

RT_CLASS_IMPLEMENT(StarChallengePlantsSurviveProps);

void StarChallengePlantsSurviveProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengePlantsSurviveProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengePlantsSurviveProps);
}

void StarChallengePlantsSurvive::onFlowerPotDied(class GridItemFlowerPot* i_arg)
{
}
