//
//  ZombieAnimRig_Magician.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCarnieMagician.h"

ZombieAnimRig_Magician::ZombieAnimRig_Magician()
{
}

ZombieAnimRig_Magician::~ZombieAnimRig_Magician()
{
}

const std::vector<std::string>& ZombieAnimRig_Magician::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_jaw", "zombie_skull", "zombie_pupil", "hat");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Magician::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arms_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Magician);
