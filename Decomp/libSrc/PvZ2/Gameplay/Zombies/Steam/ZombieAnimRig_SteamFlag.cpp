//
//  ZombieAnimRig_SteamFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_SteamFlag.h"

ZombieAnimRig_SteamFlag::ZombieAnimRig_SteamFlag()
{
}

ZombieAnimRig_SteamFlag::~ZombieAnimRig_SteamFlag()
{
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_steamflag_skull", "zombie_steamflag_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_steamflag_arm_outer_lower",
		"zombie_steamflag_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_steamflag_arm_outer_upper_01",
		"zombie_steamflag_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_SteamFlag::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray);
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_SteamFlag);
