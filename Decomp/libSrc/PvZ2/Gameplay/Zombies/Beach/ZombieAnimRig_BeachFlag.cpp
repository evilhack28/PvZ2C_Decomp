//
//  ZombieAnimRig_BeachFlag.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_BeachFlag.h"

ZombieAnimRig_BeachFlag::ZombieAnimRig_BeachFlag()
{
}

ZombieAnimRig_BeachFlag::~ZombieAnimRig_BeachFlag()
{
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_BeachFlag::getConeLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_BeachFlag::getBucketLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_BeachFlag::getFlagHandLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_BeachFlag::getNoFlagHandLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

const std::vector<std::string>& ZombieAnimRig_BeachFlag::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_basic_skull", "zombie_basic_jaw", "zombie_pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachFlag::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_basic_arm_outer_lower",
		"zombie_basic_hand_outer_01",
		"zombie_basic_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachFlag::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_BeachFlag);
