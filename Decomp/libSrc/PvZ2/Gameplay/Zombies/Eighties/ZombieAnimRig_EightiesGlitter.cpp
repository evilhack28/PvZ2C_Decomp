//
//  ZombieAnimRig_EightiesGlitter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesGlitter.h"

ZombieAnimRig_EightiesGlitter::ZombieAnimRig_EightiesGlitter()
{
}

ZombieAnimRig_EightiesGlitter::~ZombieAnimRig_EightiesGlitter()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesGlitter::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_skull",
		"zombie_jaw",
		"zombie_hair",
		"zombadu_hair_back");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesGlitter::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesGlitter::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesGlitter);

void ZombieAnimRig_EightiesGlitter::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EightiesGlitter);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EightiesGlitter);
}
