//
//  ZombieAnimRig_BullRider.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_BullRider.h"

ZombieAnimRig_BullRider::ZombieAnimRig_BullRider()
{
}

ZombieAnimRig_BullRider::~ZombieAnimRig_BullRider()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_BullRider);

bool ZombieAnimRig_BullRider::PlayFalling()
{
	return PlayAndContinue("imp fall") != -1;
}

const std::string ZombieAnimRig_BullRider::GetArmParticleName()
{
	return "particle_arm";
}

const std::string ZombieAnimRig_BullRider::GetHeadParticleName()
{
	return "particle_head";
}

const std::string ZombieAnimRig_BullRider::getDieAnimationName()
{
	return "zombie die";
}

const std::string ZombieAnimRig_BullRider::getEatAnimationName()
{
	return "zombie eat";
}

const std::string ZombieAnimRig_BullRider::getIdleAnimationName()
{
	return "zombie idle";
}

const std::string ZombieAnimRig_BullRider::getWalkAnimationName()
{
	return "zombie walk";
}
