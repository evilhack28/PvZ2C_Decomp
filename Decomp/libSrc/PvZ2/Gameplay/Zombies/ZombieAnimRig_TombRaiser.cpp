//
//  ZombieAnimRig_TombRaiser.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_TombRaiser.h"

ZombieAnimRig_TombRaiser::ZombieAnimRig_TombRaiser()
{
}

ZombieAnimRig_TombRaiser::~ZombieAnimRig_TombRaiser()
{
}

const std::vector<std::string>& ZombieAnimRig_TombRaiser::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_tr_head_top",
		"zombie_egypt_tr_jaw",
		"zombie_egypt_tr_tongue");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_TombRaiser::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_tr_arm_outer_lower",
		"zombie_egypt_tr_hand_outer_01",
		"zombie_egypt_tr_hand_outer_02",
		"zombie_egypt_tr_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_TombRaiser::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_tr_arm_outer_upper_01",
		"zombie_egypt_tr_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_TombRaiser);

void ZombieAnimRig_TombRaiser::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_TombRaiser);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_TombRaiser);
}
