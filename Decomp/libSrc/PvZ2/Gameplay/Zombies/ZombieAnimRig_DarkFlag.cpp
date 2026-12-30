//
//  ZombieAnimRig_DarkFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_DarkFlag.h"

ZombieAnimRig_DarkFlag::ZombieAnimRig_DarkFlag()
{
}

ZombieAnimRig_DarkFlag::~ZombieAnimRig_DarkFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_DarkFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DarkFlag);
