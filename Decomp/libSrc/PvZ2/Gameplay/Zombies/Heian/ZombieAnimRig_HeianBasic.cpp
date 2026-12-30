//
//  ZombieAnimRig_HeianBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_HeianBasic.h"

ZombieAnimRig_HeianBasic::ZombieAnimRig_HeianBasic()
{
}

ZombieAnimRig_HeianBasic::~ZombieAnimRig_HeianBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_HeianBasic);
