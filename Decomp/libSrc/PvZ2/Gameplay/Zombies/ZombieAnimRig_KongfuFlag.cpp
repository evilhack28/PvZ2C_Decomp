//
//  ZombieAnimRig_KongfuFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_KongfuFlag.h"

ZombieAnimRig_KongfuFlag::ZombieAnimRig_KongfuFlag()
{
}

ZombieAnimRig_KongfuFlag::~ZombieAnimRig_KongfuFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_egypt_skull", "zombie_egypt_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_arm_outer_lower",
		"zombie_egypt_hand_outer_01",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_KongfuFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_KongfuFlag);
