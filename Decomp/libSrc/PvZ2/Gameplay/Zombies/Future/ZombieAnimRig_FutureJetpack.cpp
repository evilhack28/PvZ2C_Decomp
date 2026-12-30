//
//  ZombieAnimRig_FutureJetpack.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_FutureJetpack.h"

ZombieAnimRig_FutureJetpack::ZombieAnimRig_FutureJetpack()
{
	m_discoMode = 0;
}

ZombieAnimRig_FutureJetpack::~ZombieAnimRig_FutureJetpack()
{
}

const std::vector<std::string>& ZombieAnimRig_FutureJetpack::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_skull",
		"_zombie_skull_jetpack",
		"zombie_jaw",
		"zombie_pupil",
		"jetpack_disco_glasses");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FutureJetpack::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FutureJetpack::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper2");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FutureJetpack::getDiscoLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"disco_zombie_arm_inner_lower",
		"disco_zombie_arm_inner_upper",
		"disco_zombie_arm_outer_lower",
		"disco_zombie_arm_outer_upper",
		"disco_zombie_arm_outer_upper_bone",
		"disco_zombie_foot_inner_heel",
		"disco_zombie_foot_inner_toe",
		"disco_zombie_foot_outer_heel",
		"disco_zombie_foot_outer_toe",
		"disco_zombie_leg_inner_upper",
		"disco_zombie_leg_inner_lower",
		"disco_zombie_leg_outer_lower",
		"disco_zombie_leg_upper_outer",
		"disco_zombie_torso",
		"disco_zombie_waist",
		"jetpack_disco_glasses",
		"particle_head_disco");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_FutureJetpack);

void ZombieAnimRig_FutureJetpack::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_FutureJetpack);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_discoMode);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_FutureJetpack);
}

void ZombieAnimRig_FutureJetpack::PlayFlyIdle()
{
	PlayAndContinue("up_idle");
}
