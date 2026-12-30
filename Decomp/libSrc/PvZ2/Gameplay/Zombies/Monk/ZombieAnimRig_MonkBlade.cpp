//
//  ZombieAnimRig_MonkBlade.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_MonkBlade.h"

ZombieAnimRig_MonkBlade::ZombieAnimRig_MonkBlade()
{
}

ZombieAnimRig_MonkBlade::~ZombieAnimRig_MonkBlade()
{
}

const std::vector<std::string>& ZombieAnimRig_MonkBlade::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "_zombie_kongfu_knife_head", "zombie_jaw", "zombie_skull");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkBlade::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_kongfu_knife_left hand",
		"zombie_kongfu_knife_left xsb");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkBlade::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_kongfu_knife_arm_outer_upper_01",
		"zombie_kongfu_knife_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_MonkBlade);

void ZombieAnimRig_MonkBlade::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_MonkBlade);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_FIELD(bool, m_bCrazy);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_MonkBlade);
}

const std::string ZombieAnimRig_MonkBlade::getEatAnimationName()
{
	return "eat xunhuan";
}
