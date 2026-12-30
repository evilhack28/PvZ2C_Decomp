//
//  ZombieAnimRig_ElecShieldGenerator.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieElecShieldGenerator.h"

ZombieAnimRig_ElecShieldGenerator::ZombieAnimRig_ElecShieldGenerator()
{
}

ZombieAnimRig_ElecShieldGenerator::~ZombieAnimRig_ElecShieldGenerator()
{
}

const std::vector<std::string>& ZombieAnimRig_ElecShieldGenerator::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ElecShieldGenerator::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ElecShieldGenerator::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_ElecShieldGenerator);

void ZombieAnimRig_ElecShieldGenerator::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_ElecShieldGenerator);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Mech);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_ElecShieldGenerator);
}
