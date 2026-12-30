//
//  ZombieAnimRig_MonkDrink.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_MonkDrink.h"

ZombieAnimRig_MonkDrink::ZombieAnimRig_MonkDrink()
{
	m_bCrazy = 0;
}

ZombieAnimRig_MonkDrink::~ZombieAnimRig_MonkDrink()
{
}

const std::vector<std::string>& ZombieAnimRig_MonkDrink::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "Zombie_skull", "Zombie_drink_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkDrink::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"Zombie_drink_arm_outer_lower",
		"Zombie_drink_hand_outer",
		"Zombie_drink_hand_outer_01");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_MonkDrink::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"Zombie_drink_arm_outer_upper",
		"Zombie_drink_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_MonkDrink);

void ZombieAnimRig_MonkDrink::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_MonkDrink);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bCrazy);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_MonkDrink);
}
