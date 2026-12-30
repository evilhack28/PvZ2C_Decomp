//
//  ZombieAnimRig_PirateCaptain.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_PirateCaptain.h"

ZombieAnimRig_PirateCaptain::ZombieAnimRig_PirateCaptain()
{
}

ZombieAnimRig_PirateCaptain::~ZombieAnimRig_PirateCaptain()
{
}

const std::vector<std::string>& ZombieAnimRig_PirateCaptain::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_capt_skull",
		"pirate_hat_back",
		"pirate_hat_front",
		"zombie_capt_beard",
		"zombie_capt_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateCaptain::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_capt_arm_outer_lower",
		"zombie_capt_outer_upper",
		"zombie_capt_hand_outer");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateCaptain::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_capt_outer_upper", "zombie_capt_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PirateCaptain);

void ZombieAnimRig_PirateCaptain::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_PirateCaptain);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_PirateCaptain);
}
