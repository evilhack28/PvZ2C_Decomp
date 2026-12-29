//
//  StarChallengeProtectPlant.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeProtectPlant.h"
#include "ReflectionBuilder.h"

StarChallengeProtectPlant::StarChallengeProtectPlant()
{
}

RT_CLASS_IMPLEMENT(StarChallengeProtectPlant);

RT_CLASS_IMPLEMENT(StarChallengeProtectPlantProps);

void StarChallengeProtectPlantProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeProtectPlantProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<ProtectedPlantEntry>, Plants);
	REFLECTION_CLASSBUILDER_END(StarChallengeProtectPlantProps);
}
