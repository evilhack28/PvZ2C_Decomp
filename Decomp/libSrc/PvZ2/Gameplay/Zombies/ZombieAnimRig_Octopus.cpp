//
//  ZombieAnimRig_Octopus.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachOctopus.h"

ZombieAnimRig_Octopus::ZombieAnimRig_Octopus()
{
}

ZombieAnimRig_Octopus::~ZombieAnimRig_Octopus()
{
}

const std::vector<std::string>& ZombieAnimRig_Octopus::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_octo_jaw",
		"zombie_octo_skull",
		"Pupil1",
		"Pupil2",
		"zombie_octopuss_eye",
		"zombie_octopuss_eye2",
		"zombie_octopuss_eye2_closed",
		"zombie_octopuss_eye2_half",
		"zombie_octopuss_eye_closed",
		"zombie_octopuss_eye_half",
		"zombie_octopuss_head",
		"zombie_octopuss_headback");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Octopus::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"Octopuss_eye_red",
		"octopuss_eye_red2",
		"octopuss_red_head",
		"octopuss_red_headback",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_octo_arm_outer_lower",
		"zombie_octo_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Octopus::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_octo_arm_outer_upper",
		"zombie_octo_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Octopus);

const std::string ZombieAnimRig_Octopus::getRangedAttackAnimationName()
{
	return "TOSS";
}
