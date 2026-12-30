//
//  ZombieAnimRig_PirateBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_PirateBasic.h"

ZombieAnimRig_PirateBasic::ZombieAnimRig_PirateBasic()
{
}

ZombieAnimRig_PirateBasic::~ZombieAnimRig_PirateBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_pirate_basic_skull", "zombie_pirate_basic_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_lower",
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_hand_outer_02",
		"zombie_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_armor_cone_norm",
		"zombie_pirate_armor_cone_damage_01",
		"zombie_pirate_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_armor_bucket_norm",
		"zombie_pirate_armor_bucket_damage_01",
		"zombie_pirate_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PirateBasic);
