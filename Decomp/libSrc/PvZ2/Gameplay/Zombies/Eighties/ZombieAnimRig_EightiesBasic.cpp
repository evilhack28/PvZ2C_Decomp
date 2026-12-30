//
//  ZombieAnimRig_EightiesBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesBasic.h"

ZombieAnimRig_EightiesBasic::ZombieAnimRig_EightiesBasic()
{
}

ZombieAnimRig_EightiesBasic::~ZombieAnimRig_EightiesBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getFlagHandLayerNames()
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

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_inner_lower",
		"zombie_arm_inner_upper",
		"zombie_hand_inner",
		"zombie_hand_inner_01",
		"zombie_hand_inner_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesBasic);

void ZombieAnimRig_EightiesBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EightiesBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EightiesBasic);
}
