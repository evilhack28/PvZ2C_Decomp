//
//  ZombieAnimRig_IceAgeBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_IceAgeBasic.h"

ZombieAnimRig_IceAgeBasic::ZombieAnimRig_IceAgeBasic()
{
}

ZombieAnimRig_IceAgeBasic::~ZombieAnimRig_IceAgeBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_IceAgeBasic::getIceBlockLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_iceblock_norm",
		"zombie_armor_iceblock_damage1",
		"zombie_armor_iceblock_damage2");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_IceAgeBasic);
