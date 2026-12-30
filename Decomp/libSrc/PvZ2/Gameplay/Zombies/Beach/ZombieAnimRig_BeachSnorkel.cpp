//
//  ZombieAnimRig_BeachSnorkel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachSnorkel.h"
#include "ReflectionBuilder.h"

const std::vector<std::string>& ZombieAnimRig_BeachSnorkel::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_snorkeler_pupil",
		"zombie_snorkeler_skull",
		"zombie_snorkeler_skull_01",
		"zombie_snorkeler_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachSnorkel::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_snorkeler_arm_outer_lower",
		"zombie_snorkeler_arm_outer_lower1",
		"zombie_snorkeler_basic_hand_outer_01",
		"zombie_snorkeler_hand_outer_01",
		"zombie_snorkeler_hand_outer_02",
		"zombie_snorkeler_hand_outer_1");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachSnorkel::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_snorkeler_arm_outer_lower1",
		"zombie_snorkeler_arm_outer_upper_03");
	return k_layerArray;
}

RT_CLASS_IMPLEMENT(ZombieAnimRig_BeachSnorkel);
