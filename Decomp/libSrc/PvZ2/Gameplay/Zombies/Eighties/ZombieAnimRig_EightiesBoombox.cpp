//
//  ZombieAnimRig_EightiesBoombox.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesBoombox.h"

ZombieAnimRig_EightiesBoombox::ZombieAnimRig_EightiesBoombox()
{
}

ZombieAnimRig_EightiesBoombox::~ZombieAnimRig_EightiesBoombox()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesBoombox::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_skull",
		"zombie_egypt_ra_skull_power",
		"zombie_egypt_ra_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBoombox::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_hand_outer",
		"zombie_egypt_ra_hand_outer2",
		"zombie_egypt_ra_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBoombox::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_arm_outer_upper_01",
		"zombie_egypt_ra_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesBoombox);
