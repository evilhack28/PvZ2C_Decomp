//
//  ZombieAnimRig_MonkImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_MonkImp.h"

ZombieAnimRig_MonkImp::ZombieAnimRig_MonkImp()
{
}

ZombieAnimRig_MonkImp::~ZombieAnimRig_MonkImp()
{
}

const std::vector<std::string>& ZombieAnimRig_MonkImp::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_kongfu_imp_skull", "zombie_kongfu_imp_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkImp::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_kongfu_imp_arm_outer_lower",
		"zombie_kongfu_imp_hand_outer1",
		"zombie_kongfu_imp_hand_outer2");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkImp::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_kongfu_imp_arm_outer_upper_01",
		"zombie_kongfu_imp_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_MonkImp);

void ZombieAnimRig_MonkImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_MonkImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_MonkImp);
}

bool ZombieAnimRig_MonkImp::PlayFlying()
{
	return PlayAndContinue("fly") != -1;
}
