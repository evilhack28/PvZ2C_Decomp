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

const std::vector<std::string>& ZombieAnimRig_BullRider::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_imp_skull",
		"zombie_imp_jaw",
		"zombie_cowboy_hat_back",
		"zombie_cowboy_hat_front");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BullRider::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_imp_arm_outer_lower", "zombie_imp_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BullRider::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_imp_arm_outer_upper_01",
		"zombie_imp_arm_outer_upper_02");
	return k_layerArray;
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
