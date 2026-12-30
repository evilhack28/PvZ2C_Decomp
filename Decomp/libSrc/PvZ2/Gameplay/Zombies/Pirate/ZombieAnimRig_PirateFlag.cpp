//
//  ZombieAnimRig_PirateFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_PirateFlag.h"

ZombieAnimRig_PirateFlag::ZombieAnimRig_PirateFlag()
{
}

ZombieAnimRig_PirateFlag::~ZombieAnimRig_PirateFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_pirate_basic_skull", "zombie_pirate_basic_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_lower",
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_hand_outer_02",
		"zombie_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PirateFlag);
