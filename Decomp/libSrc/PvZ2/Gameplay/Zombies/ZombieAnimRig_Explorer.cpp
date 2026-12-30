//
//  ZombieAnimRig_Explorer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Explorer.h"

ZombieAnimRig_Explorer::ZombieAnimRig_Explorer()
{
}

ZombieAnimRig_Explorer::~ZombieAnimRig_Explorer()
{
}

const std::vector<std::string>& ZombieAnimRig_Explorer::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_expl_skull", "zombie_expl_jaw", "zombie_expl_hat");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Explorer::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_expl_arm_outer_lower",
		"zombie_expl_hand_outer",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Explorer::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_expl_arm_outer_upper_01",
		"zombie_expl_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Explorer);
