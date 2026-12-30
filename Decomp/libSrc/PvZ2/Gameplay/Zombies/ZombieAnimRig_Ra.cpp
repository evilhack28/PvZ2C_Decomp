//
//  ZombieAnimRig_Ra.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Ra.h"

ZombieAnimRig_Ra::ZombieAnimRig_Ra()
{
}

ZombieAnimRig_Ra::~ZombieAnimRig_Ra()
{
}

const std::vector<std::string>& ZombieAnimRig_Ra::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_skull",
		"zombie_egypt_ra_skull_power",
		"zombie_egypt_ra_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Ra::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_hand_outer",
		"zombie_egypt_ra_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Ra::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_ra_arm_outer_upper_01",
		"zombie_egypt_ra_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Ra);
