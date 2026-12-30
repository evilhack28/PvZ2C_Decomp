//
//  ZombieAnimRig_DinoBully.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoBully.h"

ZombieAnimRig_DinoBully::ZombieAnimRig_DinoBully()
{
}

ZombieAnimRig_DinoBully::~ZombieAnimRig_DinoBully()
{
}

const std::vector<std::string>& ZombieAnimRig_DinoBully::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"_zombie_head_idle",
		"zombie_troglobite_head",
		"zombie_troglobite_jaw",
		"zombie_troglobite_skull"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBully::getArmLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"zombie_troglobite_arm_outer_lower",
		"zombie_troglobite_hand_outer",
		"zombie_troglobite_hand_oute_push",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DinoBully::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_upper",
		"zombie_troglobite_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DinoBully);

void ZombieAnimRig_DinoBully::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_DinoBully);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_DinoBasic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_DinoBully);
}
