//
//  ZombieAnimRig_PushEgg.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoPushEgg.h"

ZombieAnimRig_PushEgg::ZombieAnimRig_PushEgg()
{
}

ZombieAnimRig_PushEgg::~ZombieAnimRig_PushEgg()
{
}

const std::vector<std::string>& ZombieAnimRig_PushEgg::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_imp_arm_outer_upper_01",
		"zombie_imp_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PushEgg::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = { "zombie_imp_skull", "zombie_imp_jaw", "maozi1", "maozi2" };
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PushEgg::getArmLayerNames()
{
	static std::vector<std::string> k_layerArray = { "zombie_imp_arm_outer_lower", "zombie_imp_hand_outer" };
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PushEgg);

void ZombieAnimRig_PushEgg::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_PushEgg);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieWithPushingActionAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_PushEgg);
}
