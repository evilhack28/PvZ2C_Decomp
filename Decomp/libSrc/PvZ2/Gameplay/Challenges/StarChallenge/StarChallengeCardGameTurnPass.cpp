//
//  StarChallengeCardGameTurnPass.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "StarChallengeCardGameTurnPass.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(StarChallengeCardGameTurnPass);

RT_CLASS_IMPLEMENT(StarChallengeCardGameTurnPassProps);

void StarChallengeCardGameTurnPassProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StarChallengeCardGameTurnPassProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LevelModuleProperties);

		REFLECTION_CLASSBUILDER_FIELD(int, Count);
	REFLECTION_CLASSBUILDER_END(StarChallengeCardGameTurnPassProps);
}
