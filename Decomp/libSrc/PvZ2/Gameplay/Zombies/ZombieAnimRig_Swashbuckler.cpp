//
//  ZombieAnimRig_Swashbuckler.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSwashbuckler.h"

ZombieAnimRig_Swashbuckler::ZombieAnimRig_Swashbuckler()
{
}

ZombieAnimRig_Swashbuckler::~ZombieAnimRig_Swashbuckler()
{
}

const std::vector<std::string>& ZombieAnimRig_Swashbuckler::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_swash_skull", "zombie_swash_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Swashbuckler::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_swash_arm_outer_lower",
		"zombie_swash_hand_outer_01",
		"zombie_swash_hand_outer_02",
		"zombie_swash_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Swashbuckler::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_swash_arm_outer_upper_01",
		"zombie_swash_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Swashbuckler);

void ZombieAnimRig_Swashbuckler::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Swashbuckler);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Swashbuckler);
}
