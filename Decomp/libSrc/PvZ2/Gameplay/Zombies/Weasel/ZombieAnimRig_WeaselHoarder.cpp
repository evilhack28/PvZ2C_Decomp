//
//  ZombieAnimRig_WeaselHoarder.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_ChickenFarmer.h"

ZombieAnimRig_WeaselHoarder::ZombieAnimRig_WeaselHoarder()
{
}

ZombieAnimRig_WeaselHoarder::~ZombieAnimRig_WeaselHoarder()
{
}

const std::vector<std::string>& ZombieAnimRig_WeaselHoarder::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_skull",
		"zombie_jaw",
		"zombie_pupil",
		"zombie_skull_tree");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_WeaselHoarder::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_WeaselHoarder::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_upper",
		"zombie_farmer_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_WeaselHoarder);

void ZombieAnimRig_WeaselHoarder::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_WeaselHoarder);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_ChickenFarmer);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<ZombieChickenFarmer>, m_zombiePtr);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_WeaselHoarder);
}
