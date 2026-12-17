//
//  CollectableHeroPlantFakeSun.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableSun.h"
#include "Collectable.h"
#include "ReflectionBuilder.h"

CollectableHeroPlantFakeSun::CollectableHeroPlantFakeSun()
{
	SunValue = 0;
}

RT_CLASS_IMPLEMENT(CollectableHeroPlantFakeSun);

void CollectableHeroPlantFakeSun::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableHeroPlantFakeSun);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Collectable);

		REFLECTION_CLASSBUILDER_FIELD(int, SunValue);
	REFLECTION_CLASSBUILDER_END(CollectableHeroPlantFakeSun);
}

void CollectableHeroPlantFakeSun::onFinishMotion()
{
	Collectable::onFinishMotion();
}
