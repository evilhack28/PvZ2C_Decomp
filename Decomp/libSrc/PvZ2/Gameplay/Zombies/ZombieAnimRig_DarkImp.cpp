//
//  ZombieAnimRig_DarkImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_DarkImp.h"

ZombieAnimRig_DarkImp::ZombieAnimRig_DarkImp()
{
}

ZombieAnimRig_DarkImp::~ZombieAnimRig_DarkImp()
{
}

const std::vector<std::string>& ZombieAnimRig_DarkImp::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkImp::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkImp::getCrownLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_crown_norm",
		"zombie_armor_crown_damage_01",
		"zombie_armor_crown_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DarkImp);
