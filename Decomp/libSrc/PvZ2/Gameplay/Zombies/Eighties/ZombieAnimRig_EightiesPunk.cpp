//
//  ZombieAnimRig_EightiesPunk.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesPunk.h"

ZombieAnimRig_EightiesPunk::ZombieAnimRig_EightiesPunk()
{
	m_isJamming = 0;
}

ZombieAnimRig_EightiesPunk::~ZombieAnimRig_EightiesPunk()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesPunk::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesPunk::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03",
		"zombie_hand_outer_04",
		"zombie_arm_outer_lower",
		"zombie_arm_outer_lower2",
		"zombie_arm_outer_upper");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesPunk::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arms_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesPunk);

void ZombieAnimRig_EightiesPunk::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EightiesPunk);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_isJamming);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EightiesPunk);
}
