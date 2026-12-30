//
//  ZombieAnimRig_Qigong.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Qigong.h"

ZombieAnimRig_Qigong::ZombieAnimRig_Qigong()
{
}

ZombieAnimRig_Qigong::~ZombieAnimRig_Qigong()
{
}

const std::vector<std::string>& ZombieAnimRig_Qigong::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_pirate_basic_skull", "zombie_pirate_basic_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Qigong::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_lower",
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Qigong::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_upper_01",
		"zombie_pirate_basic_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Qigong);

void ZombieAnimRig_Qigong::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Qigong);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Qigong);
}
