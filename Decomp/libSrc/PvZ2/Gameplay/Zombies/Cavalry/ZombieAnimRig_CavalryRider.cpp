//
//  ZombieAnimRig_CavalryRider.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCavalryRider.h"

ZombieAnimRig_CavalryRider::ZombieAnimRig_CavalryRider()
{
}

ZombieAnimRig_CavalryRider::~ZombieAnimRig_CavalryRider()
{
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_lower", "zombie_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "FIXME, 0 size array");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getConeLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_cone_norm",
		"zombie_armor_cone_damage_01",
		"zombie_armor_cone_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getBucketLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_bucket_norm",
		"zombie_armor_bucket_damage_01",
		"zombie_armor_bucket_damage_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_CavalryRider::getCrownLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_armor_crown_norm",
		"zombie_armor_crown_damage_01",
		"zombie_armor_crown_damage_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_CavalryRider);

void ZombieAnimRig_CavalryRider::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_CavalryRider);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_CavalryRider);
}

const std::string ZombieAnimRig_CavalryRider::GetArmParticleName()
{
	return "particle_arm";
}

const std::string ZombieAnimRig_CavalryRider::GetHeadParticleName()
{
	return "particle_head";
}

const std::string ZombieAnimRig_CavalryRider::getDieAnimationName()
{
	return "zombie die";
}

const std::string ZombieAnimRig_CavalryRider::getEatAnimationName()
{
	return "zombie eat";
}

const std::string ZombieAnimRig_CavalryRider::getIdleAnimationName()
{
	return "zombie idle";
}

const std::string ZombieAnimRig_CavalryRider::getWalkAnimationName()
{
	return "zombie walk";
}

const std::string ZombieAnimRig_CavalryRider::getStunAnimationName()
{
	return "zombie stun";
}
