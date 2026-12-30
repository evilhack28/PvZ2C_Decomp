//
//  ZombieAnimRig_EightiesArcade.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieEightiesArcade.h"

ZombieAnimRig_EightiesArcade::ZombieAnimRig_EightiesArcade()
{
}

ZombieAnimRig_EightiesArcade::~ZombieAnimRig_EightiesArcade()
{
}

const std::vector<std::string>& ZombieAnimRig_EightiesArcade::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_troglobite_jaw", "zombie_troglobite_skull");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesArcade::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_lower",
		"zombie_troglobite_hand_outer",
		"zombie_troglobite_hand_oute_push",
		"zombie_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EightiesArcade::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_upper",
		"zombie_troglobite_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EightiesArcade);

void ZombieAnimRig_EightiesArcade::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EightiesArcade);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieWithPushingActionAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EightiesArcade);
}
