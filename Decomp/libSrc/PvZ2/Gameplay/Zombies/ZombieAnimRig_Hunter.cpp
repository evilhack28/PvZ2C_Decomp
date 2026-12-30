//
//  ZombieAnimRig_Hunter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieIceAgeHunter.h"

ZombieAnimRig_Hunter::ZombieAnimRig_Hunter()
{
}

ZombieAnimRig_Hunter::~ZombieAnimRig_Hunter()
{
}

const std::vector<std::string>& ZombieAnimRig_Hunter::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_jaw", "zombie_pupil", "zombie_skull");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Hunter::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_lower", "zombie_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Hunter::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Hunter);

const std::string ZombieAnimRig_Hunter::getRangedAttackAnimationName()
{
	return "throw";
}
