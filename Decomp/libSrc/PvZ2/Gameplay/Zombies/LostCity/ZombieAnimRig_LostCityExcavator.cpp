//
//  ZombieAnimRig_LostCityExcavator.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieLostCityExcavator.h"

ZombieAnimRig_LostCityExcavator::ZombieAnimRig_LostCityExcavator()
{
	m_hasShovel = 1;
}

ZombieAnimRig_LostCityExcavator::~ZombieAnimRig_LostCityExcavator()
{
}

const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03",
		"zombie_hand_outer_no_shovel",
		"zombie_arm_outer_upper",
		"zombie_arm_outer_upper_bone",
		"zombie_hand_grip");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getShovelLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "particle_shovel");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_LostCityExcavator);

void ZombieAnimRig_LostCityExcavator::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_LostCityExcavator);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasShovel);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_LostCityExcavator);
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getFlagHandLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getNoFlagHandLayerNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}

#include "ZombieAnimRig_Basic.h"
const std::vector<std::string>& ZombieAnimRig_LostCityExcavator::getArmReplacementPairNames()
{
	return ZombieAnimRig_Basic::getEmptyLayerNames();
}
