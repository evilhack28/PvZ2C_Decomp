//
//  BoomFlowerPlantfoodProjectileProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "Plant_BoomFlower.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BoomFlowerPlantfoodProjectileProps);

void BoomFlowerPlantfoodProjectileProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BoomFlowerPlantfoodProjectileProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ProjectilePropertySheet);

	REFLECTION_CLASSBUILDER_END(BoomFlowerPlantfoodProjectileProps);
}
