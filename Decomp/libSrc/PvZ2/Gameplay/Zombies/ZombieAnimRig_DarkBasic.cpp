//
//  ZombieAnimRig_DarkBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_DarkBasic.h"

ZombieAnimRig_DarkBasic::ZombieAnimRig_DarkBasic()
{
}

ZombieAnimRig_DarkBasic::~ZombieAnimRig_DarkBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkBasic::getCrownLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_crown_norm",
		"zombie_armor_crown_damage_01",
		"zombie_armor_crown_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DarkBasic);
