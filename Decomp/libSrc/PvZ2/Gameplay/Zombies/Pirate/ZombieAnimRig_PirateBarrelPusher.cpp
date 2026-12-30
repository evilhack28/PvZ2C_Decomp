//
//  ZombieAnimRig_PirateBarrelPusher.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_PirateBarrelPusher.h"

ZombieAnimRig_PirateBarrelPusher::ZombieAnimRig_PirateBarrelPusher()
{
	m_hasShield = 1;
}

ZombieAnimRig_PirateBarrelPusher::~ZombieAnimRig_PirateBarrelPusher()
{
}

const std::vector<std::string>& ZombieAnimRig_PirateBarrelPusher::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_barrel_skull", "zombie_barrel_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBarrelPusher::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_barrel_arm_outer_lower",
		"zombie_barrel_hand_outer_01",
		"zombie_barrel_hand_outer_02",
		"zombie_barrel_hand_outer_03",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_PirateBarrelPusher::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_barrel_arm_outer_upper_01",
		"zombie_barrel_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PirateBarrelPusher);

void ZombieAnimRig_PirateBarrelPusher::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_PirateBarrelPusher);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasShield);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_PirateBarrelPusher);
}
