//
//  ZombieAnimRig_CowboyFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_CowboyFlag.h"

ZombieAnimRig_CowboyFlag::ZombieAnimRig_CowboyFlag()
{
}

ZombieAnimRig_CowboyFlag::~ZombieAnimRig_CowboyFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_west_skull", "zombie_west_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_west_arm_outer_lower",
		"zombie_west_hand_outer",
		"zombie_west_hand_outer_upper");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_west_arm_outer_upper_01",
		"zombie_west_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_CowboyFlag);
