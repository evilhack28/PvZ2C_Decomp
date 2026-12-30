//
//  ZombieAnimRig_Prospector.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Prospector.h"

ZombieAnimRig_Prospector::ZombieAnimRig_Prospector()
{
	m_dynamiteState = (decltype(m_dynamiteState))0;
}

ZombieAnimRig_Prospector::~ZombieAnimRig_Prospector()
{
}

const std::vector<std::string>& ZombieAnimRig_Prospector::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_skull_01",
		"zombie_pros_skull_02",
		"zombie_pros_skull_03",
		"zombie_pros_skull_04",
		"zombie_pros_jaw",
		"zombie_pros_beard");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Prospector::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_arm_outer_lower",
		"zombie_pros_hand_outer_01",
		"zombie_pros_hand_outer_02");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Prospector::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_arm_outer_upper_01",
		"zombie_pros_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Prospector);

void ZombieAnimRig_Prospector::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Prospector);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Prospector);
}

void ZombieAnimRig_Prospector::PlayFly()
{
	PlayAndContinue("fly");
}
