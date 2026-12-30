//
//  ZombieAnimRig_RelicHunter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieLostCityRelicHunter.h"

ZombieAnimRig_RelicHunter::ZombieAnimRig_RelicHunter()
{
}

ZombieAnimRig_RelicHunter::~ZombieAnimRig_RelicHunter()
{
}

const std::vector<std::string>& ZombieAnimRig_RelicHunter::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_relichunter_skull", "zombie_relichunter_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RelicHunter::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_relichunter_arm_outer_lower",
		"zombie_relichunter_hand_outer_01",
		"zombie_relichunter_hand_outer_02",
		"zombie_relichunter_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_RelicHunter::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_relichunter_arm_outer_upper_01",
		"zombie_relichunter_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_RelicHunter);

void ZombieAnimRig_RelicHunter::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_RelicHunter);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Swashbuckler);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_RelicHunter);
}
