//
//  ZombieAnimRig_HeianSushi.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieHeianSushi.h"

ZombieAnimRig_HeianSushi::ZombieAnimRig_HeianSushi()
{
}

ZombieAnimRig_HeianSushi::~ZombieAnimRig_HeianSushi()
{
}

const std::vector<std::string>& ZombieAnimRig_HeianSushi::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_octo_skull", "zombie_octo_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianSushi::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_octo_arm_outer_lower",
		"zombie_octo_hand_outer",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_HeianSushi::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_octo_arm_outer_upper",
		"zombie_octo_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_HeianSushi);

void ZombieAnimRig_HeianSushi::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_HeianSushi);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_HeianSushi);
}
