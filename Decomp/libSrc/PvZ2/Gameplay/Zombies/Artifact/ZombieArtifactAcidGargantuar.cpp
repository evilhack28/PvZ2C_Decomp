//
//  ZombieArtifactAcidGargantuar.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieArtifactAcidGargantuar);

void ZombieArtifactAcidGargantuar::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieArtifactAcidGargantuar);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieGargantuar);

	REFLECTION_CLASSBUILDER_END(ZombieArtifactAcidGargantuar);
}

DamageTypeFlags ZombieArtifactAcidGargantuar::getEatingDamageType() const
{
	return DAMAGE_ARTIFACT_ACID | DAMAGE_POISON;
}
