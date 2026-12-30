//
//  ZombieAnimRig_Ballet.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBallet.h"

ZombieAnimRig_Ballet::ZombieAnimRig_Ballet()
{
}

ZombieAnimRig_Ballet::~ZombieAnimRig_Ballet()
{
}

const std::vector<std::string>& ZombieAnimRig_Ballet::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Ballet::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Ballet::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

void ZombieAnimRig_Ballet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Ballet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ZombieBallet>, m_zombie);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Ballet);
}

const std::string ZombieAnimRig_Ballet::getEatAnimationName()
{
	return "attack";
}
