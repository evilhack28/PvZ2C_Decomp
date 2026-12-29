//
//  ZombieFairyTaleWitch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieFairyTaleWitch.h"
#include "Zombie.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieFairyTaleWitch);

RT_CLASS_IMPLEMENT(ZombieFairyTaleWitchProps);

void ZombieFairyTaleWitchProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieFairyTaleWitchProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(Point, TransformOffset);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ProjectilePropertySheet>, Projectile);
		REFLECTION_CLASSBUILDER_FIELD(PlantRestrictionSet, TargetablePlantTypes);
	REFLECTION_CLASSBUILDER_END(ZombieFairyTaleWitchProps);
}

void ZombieFairyTaleWitch::onZombieInitialize()
{
	Zombie::onZombieInitialize();
}

std::string ZombieFairyTaleWitch::getTransformType()
{
	return "frog";
}
