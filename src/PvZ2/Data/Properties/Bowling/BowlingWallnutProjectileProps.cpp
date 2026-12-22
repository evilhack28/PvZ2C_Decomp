//
//  BowlingWallnutProjectileProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "BowlingGameTools.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BowlingWallnutProjectileProps);

void BowlingWallnutProjectileProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BowlingWallnutProjectileProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BowlingBulbProjectileProps);

		REFLECTION_CLASSBUILDER_FIELD(int, LootInrementCount);
	REFLECTION_CLASSBUILDER_END(BowlingWallnutProjectileProps);
}
