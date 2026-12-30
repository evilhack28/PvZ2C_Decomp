//
//  ZombieAnimRig_SkyCityBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_SkyCityBasic.h"

ZombieAnimRig_SkyCityBasic::ZombieAnimRig_SkyCityBasic()
{
}

ZombieAnimRig_SkyCityBasic::~ZombieAnimRig_SkyCityBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "_zombie_skull_jetpack", "zombie_jaw", "goggles");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "_JetPack_body_flag");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_SkyCityBasic);

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_SkyCityBasic::getNoFlagHandLayerNames()
{
	return ZombieAnimRig_Basic::getBoxLayerNames();
}
