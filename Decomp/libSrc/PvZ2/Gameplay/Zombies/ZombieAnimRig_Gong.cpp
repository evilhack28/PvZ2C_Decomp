//
//  ZombieAnimRig_Gong.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Gong.h"

ZombieAnimRig_Gong::ZombieAnimRig_Gong()
{
}

ZombieAnimRig_Gong::~ZombieAnimRig_Gong()
{
}

const std::vector<std::string>& ZombieAnimRig_Gong::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_pirate_basic_skull", "zombie_pirate_basic_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Gong::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Gong::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_upper_01",
		"zombie_pirate_basic_arm_outer_upper_02",
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_arm_outer_upper_02",
		"zombie_pirate_basic_hand_outer_02",
		"zombie_pirate_basic_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Gong);
