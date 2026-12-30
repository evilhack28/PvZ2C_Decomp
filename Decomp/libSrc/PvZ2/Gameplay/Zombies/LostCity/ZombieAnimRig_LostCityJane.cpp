//
//  ZombieAnimRig_LostCityJane.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieLostCityJane.h"

ZombieAnimRig_LostCityJane::ZombieAnimRig_LostCityJane()
{
}

ZombieAnimRig_LostCityJane::~ZombieAnimRig_LostCityJane()
{
}

const std::vector<std::string>& ZombieAnimRig_LostCityJane::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_LostCityJane::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_04",
		"zombie_hand_outer_05");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_LostCityJane::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_LostCityJane);
