//
//  ZombieAnimRig_Tutorial.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Tutorial.h"

ZombieAnimRig_Tutorial::ZombieAnimRig_Tutorial()
{
}

ZombieAnimRig_Tutorial::~ZombieAnimRig_Tutorial()
{
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Tutorial::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Tutorial);

void ZombieAnimRig_Tutorial::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Tutorial);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Tutorial);
}
