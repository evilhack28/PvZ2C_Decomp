//
//  ZombieAnimRig_HeianAkinndo.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAkinndo.h"

ZombieAnimRig_HeianAkinndo::ZombieAnimRig_HeianAkinndo()
{
}

ZombieAnimRig_HeianAkinndo::~ZombieAnimRig_HeianAkinndo()
{
}

const std::vector<std::string>& ZombieAnimRig_HeianAkinndo::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_heian_akinndo_skull",
		"hat",
		"zombie_heian_akinndo_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianAkinndo::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_heian_akinndo_hand_outer",
		"zombie_heian_akinndo_hand_outer2",
		"zombie_heian_akinndo_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianAkinndo::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_heian_akinndo_arm_outer_upper_01",
		"zombie_heian_akinndo_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_HeianAkinndo);
