//
//  ZombieAnimRig_EgyptBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_EgyptBasic.h"

ZombieAnimRig_EgyptBasic::ZombieAnimRig_EgyptBasic()
{
}

ZombieAnimRig_EgyptBasic::~ZombieAnimRig_EgyptBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_egypt_skull", "zombie_egypt_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_arm_outer_lower",
		"zombie_egypt_hand_outer_01",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_armor1_norm",
		"zombie_egypt_armor1_damage_01",
		"zombie_egypt_armor1_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_armor2_norm",
		"zombie_egypt_armor2_damage_01",
		"zombie_egypt_armor2_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptBasic::getHelmetLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_armor3_norm",
		"zombie_egypt_armor3_damage_01",
		"zombie_egypt_armor3_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EgyptBasic);
