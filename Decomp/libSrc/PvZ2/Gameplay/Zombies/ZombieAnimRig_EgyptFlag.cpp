//
//  ZombieAnimRig_EgyptFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_EgyptFlag.h"

ZombieAnimRig_EgyptFlag::ZombieAnimRig_EgyptFlag()
{
}

ZombieAnimRig_EgyptFlag::~ZombieAnimRig_EgyptFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_egyptflag_skull", "zombie_egyptflag_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_arm_outer_lower",
		"zombie_egyptflag_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_arm_outer_upper_01",
		"zombie_egyptflag_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EgyptFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EgyptFlag);
