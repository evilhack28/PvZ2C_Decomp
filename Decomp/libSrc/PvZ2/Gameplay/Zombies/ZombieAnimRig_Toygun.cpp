//
//  ZombieAnimRig_Toygun.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieToygun.h"
#include "ReflectionBuilder.h"

const std::vector<std::string>& ZombieAnimRig_Toygun::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_capt_skull", "zombie_capt_skull2", "zombie_capt_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Toygun::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_capt_arm_outer_lower",
		"zombie_capt_outer_upper",
		"zombie_capt_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Toygun::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_capt_outer_upper", "zombie_capt_outer_upper_bone");
	return k_layerArray;
}

RT_CLASS_IMPLEMENT(ZombieAnimRig_Toygun);
