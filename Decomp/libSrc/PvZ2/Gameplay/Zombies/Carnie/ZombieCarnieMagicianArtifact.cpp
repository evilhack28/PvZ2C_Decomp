//
//  ZombieCarnieMagicianArtifact.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCarnieMagician.h"
#include "Zombie.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieCarnieMagicianArtifact);

void ZombieCarnieMagicianArtifact::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieCarnieMagicianArtifact);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieCarnieMagician);

		REFLECTION_CLASSBUILDER_FIELD(int, m_recoveryTimes);
		REFLECTION_CLASSBUILDER_FIELD(float, m_magichatHitpoints);
	REFLECTION_CLASSBUILDER_END(ZombieCarnieMagicianArtifact);
}

void ZombieCarnieMagicianArtifact::onDestroy()
{
	Zombie::onDestroy();
}

bool ZombieCarnieMagicianArtifact::CanBeTargetedByPlant(const RtWeakPtr<PlantType> i_arg0, bool i_arg1) const
{
	return false;
}
