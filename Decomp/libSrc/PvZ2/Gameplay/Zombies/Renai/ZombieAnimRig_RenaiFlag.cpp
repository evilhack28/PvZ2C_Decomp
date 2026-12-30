//
//  ZombieAnimRig_RenaiFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_RenaiFlag.h"

ZombieAnimRig_RenaiFlag::ZombieAnimRig_RenaiFlag()
{
}

ZombieAnimRig_RenaiFlag::~ZombieAnimRig_RenaiFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_steamflag_skull", "zombie_steamflag_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_steamflag_arm_outer_lower",
		"zombie_steamflag_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_steamflag_arm_outer_upper_01",
		"zombie_steamflag_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RenaiFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_RenaiFlag);
