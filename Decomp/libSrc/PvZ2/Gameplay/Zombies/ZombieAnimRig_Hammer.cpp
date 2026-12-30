//
//  ZombieAnimRig_Hammer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Hammer.h"

ZombieAnimRig_Hammer::ZombieAnimRig_Hammer()
{
}

ZombieAnimRig_Hammer::~ZombieAnimRig_Hammer()
{
}

const std::vector<std::string>& ZombieAnimRig_Hammer::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_egypt_skull", "zombie_egypt_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Hammer::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_arm_outer_lower",
		"zombie_pros_hand_outer_01",
		"zombie_pros_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Hammer::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_arm_outer_upper",
		"zombie_egypt_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Hammer);

void ZombieAnimRig_Hammer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Hammer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Hammer);
}

#include "ZombieAnimRig.h"
void ZombieAnimRig_Hammer::onPopAnimInitialized()
{
	 ZombieAnimRig::onPopAnimInitialized();
}

void ZombieAnimRig_Hammer::PlayBlock()
{
	PlayAndContinue("attack3_attack");
}

void ZombieAnimRig_Hammer::PlayRest()
{
	PlayAndContinue("rest");
}
