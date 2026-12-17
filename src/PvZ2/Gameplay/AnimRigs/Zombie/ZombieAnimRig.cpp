//
//  ZombieAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig.h"

bool ZombieAnimRig::IsReadyToDie()
{
	return true;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig);

void ZombieAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_state);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_needsToDieRequestedTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_readyToDie);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig);
}

void ZombieAnimRig::CursorAnimChange(class Zombie* i_zombie)
{
}

const std::string ZombieAnimRig::getWalkAnimationName()
{
	return "walk";
}


void ZombieAnimRig::SetGroundTrackName(const std::string& i_groundTrackName)
{
	m_groundTrackName = i_groundTrackName;
}

const std::string ZombieAnimRig::GetArmParticleName()
{
	return "particle_arm";
}

const std::string ZombieAnimRig::GetHeadParticleName()
{
	return "particle_head";
}

const std::string ZombieAnimRig::getDieAnimationName()
{
	return "die";
}

const std::string ZombieAnimRig::getEatAnimationName()
{
	return "eat";
}

const std::string ZombieAnimRig::getIdleAnimationName()
{
	return "idle";
}

const std::string ZombieAnimRig::getAttackAnimationName()
{
	return "attack";
}

const std::string ZombieAnimRig::getInkName()
{
	return "ink";
}

const std::string ZombieAnimRig::getButterName()
{
	return "butter";
}

const std::string ZombieAnimRig::getStunAnimationName()
{
	return "stun";
}

const std::string ZombieAnimRig::getWalkReverseAnimationName()
{
	return "walk_off";
}

const std::string ZombieAnimRig::getRangedAttackAnimationName()
{
	return "ranged";
}
