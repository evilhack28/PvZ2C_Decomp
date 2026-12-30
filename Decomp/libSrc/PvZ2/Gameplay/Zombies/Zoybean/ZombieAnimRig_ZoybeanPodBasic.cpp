//
//  ZombieAnimRig_ZoybeanPodBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieZoybeanPodBasic.h"

ZombieAnimRig_ZoybeanPodBasic::~ZombieAnimRig_ZoybeanPodBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_ZoybeanPodBasic::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil", "zombie_hair");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ZoybeanPodBasic::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ZoybeanPodBasic::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ZoybeanPodBasic::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

void ZombieAnimRig_ZoybeanPodBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_ZoybeanPodBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_ZoybeanPodBasic);
}

#include "ZombieAnimRig_Basic.h"
void ZombieAnimRig_ZoybeanPodBasic::onPopAnimInitialized()
{
	 ZombieAnimRig_Basic::onPopAnimInitialized();
}
