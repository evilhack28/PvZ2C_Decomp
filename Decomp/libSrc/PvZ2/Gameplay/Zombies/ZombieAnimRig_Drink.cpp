//
//  ZombieAnimRig_Drink.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Drink.h"

ZombieAnimRig_Drink::ZombieAnimRig_Drink()
{
	m_bCrazy = 0;
}

ZombieAnimRig_Drink::~ZombieAnimRig_Drink()
{
}

const std::vector<std::string>& ZombieAnimRig_Drink::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_skull",
		"zombie_pirate_basic_skull2",
		"zombie_pirate_basic_skull3",
		"zombie_pirate_basic_jaw",
		"zombie_pirate_basic_jaw2",
		"zombie_pirate_basic_jaw3");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Drink::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_lower",
		"zombie_pirate_basic_arm_outer_lower2",
		"zombie_pirate_basic_hand_outer_01",
		"zombie_pirate_basic_hand_outer_02",
		"zombie_pirate_basic_hand_outer_012",
		"zombie_pirate_basic_hand_outer_022");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Drink::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pirate_basic_arm_outer_upper_01",
		"zombie_pirate_basic_arm_outer_upper_02",
		"zombie_pirate_basic_arm_outer_upper_012",
		"zombie_pirate_basic_arm_outer_upper_022",
		"zombie_pirate_basic_arm_outer_upper_013",
		"zombie_pirate_basic_arm_outer_upper_023");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Drink);

void ZombieAnimRig_Drink::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Drink);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bCrazy);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Drink);
}
