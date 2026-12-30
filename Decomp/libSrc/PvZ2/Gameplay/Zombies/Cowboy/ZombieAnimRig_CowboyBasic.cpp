//
//  ZombieAnimRig_CowboyBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_CowboyBasic.h"

ZombieAnimRig_CowboyBasic::ZombieAnimRig_CowboyBasic()
{
	m_dancing = 0;
}

ZombieAnimRig_CowboyBasic::~ZombieAnimRig_CowboyBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_west_skull", "zombie_west_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_west_arm_outer_lower",
		"zombie_west_hand_outer",
		"zombie_west_hand_outer_upper");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_west_armor_cone_norm",
		"zombie_west_armor_cone_damage_01",
		"zombie_west_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CowboyBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_west_armor_bucket_norm",
		"zombie_west_armor_bucket_damage_01",
		"zombie_west_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_CowboyBasic);
