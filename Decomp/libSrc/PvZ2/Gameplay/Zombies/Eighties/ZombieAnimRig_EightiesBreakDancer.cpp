//
//  ZombieAnimRig_EightiesBreakDancer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesBreakDancer.h"

ZombieAnimRig_EightiesBreakDancer::~ZombieAnimRig_EightiesBreakDancer()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesBreakDancer::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBreakDancer::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03",
		"zombie_hand_outer_04");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesBreakDancer::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesBreakDancer);

void ZombieAnimRig_EightiesBreakDancer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EightiesBreakDancer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_jamActive);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EightiesBreakDancer);
}
