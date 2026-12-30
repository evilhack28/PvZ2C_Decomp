//
//  ZombieAnimRig_FairyTaleFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_FairyTaleFlag.h"

ZombieAnimRig_FairyTaleFlag::ZombieAnimRig_FairyTaleFlag()
{
}

ZombieAnimRig_FairyTaleFlag::~ZombieAnimRig_FairyTaleFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_arm_outer_upper",
		"zombie_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_FairyTaleFlag);
