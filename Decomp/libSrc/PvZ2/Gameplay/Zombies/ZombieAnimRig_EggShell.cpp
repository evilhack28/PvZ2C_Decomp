//
//  ZombieAnimRig_EggShell.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoEggShell.h"

ZombieAnimRig_EggShell::~ZombieAnimRig_EggShell()
{
}

const std::vector<std::string>& ZombieAnimRig_EggShell::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_imp_skull", "zombie_imp_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EggShell::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_imp_arm_outer_lower", "zombie_imp_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EggShell::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_imp_arm_outer_upper_01",
		"zombie_imp_arm_outer_upper_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_EggShell::getHelmetLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "head_danke3", "head_danke2", "head_danke1");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_EggShell);

void ZombieAnimRig_EggShell::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_EggShell);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_EggShell);
}
