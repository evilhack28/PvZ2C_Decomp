//
//  ZombieAnimRig_DinoBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoBasic.h"

ZombieAnimRig_DinoBasic::ZombieAnimRig_DinoBasic()
{
}

ZombieAnimRig_DinoBasic::~ZombieAnimRig_DinoBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"flag_01",
		"flag_stick",
		"zombie_hand_inner_01_flag",
		"zombie_hand_inner_02_flag",
		"zombie_hand_inner_03_flag",
		"zombie_hand_inner3b_flag",
		"zombie_hand_inner4b_flag",
		"zombie_hand_inner_05_flag",
		"zombie_arm_inner_upper_flag",
		"zombie_arm_inner_lower_flag");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_inner_lower",
		"zombie_arm_inner_upper",
		"zombie_hand_inner4b",
		"zombie_hand_inner_01",
		"zombie_hand_inner_02",
		"zombie_hand_inner_05");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBasic::getCrownLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_skull_norm",
		"zombie_armor_skull_damage_01",
		"zombie_armor_skull_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DinoBasic);

void ZombieAnimRig_DinoBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_DinoBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_DinoBasic);
}
