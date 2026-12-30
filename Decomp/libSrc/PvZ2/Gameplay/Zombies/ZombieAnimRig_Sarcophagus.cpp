//
//  ZombieAnimRig_Sarcophagus.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Sarcophagus.h"

ZombieAnimRig_Sarcophagus::ZombieAnimRig_Sarcophagus()
{
}

ZombieAnimRig_Sarcophagus::~ZombieAnimRig_Sarcophagus()
{
}

const std::vector<std::string>& ZombieAnimRig_Sarcophagus::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_skull",
		"zombie_egypt_jaw",
		"zombie_egypt_sarc_power");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Sarcophagus::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_hand_outer_01",
		"zombie_egypt_hand_outer_02",
		"zombie_egypt_hand_outer_03",
		"zombie_egypt_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Sarcophagus::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_arm_outer_upper",
		"zombie_egypt_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Sarcophagus::getSarcophagusLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egypt_sarcophagus_norm",
		"zombie_egypt_sarcophagus_damage1",
		"zombie_egypt_sarcophagus_damage2");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Sarcophagus);

void ZombieAnimRig_Sarcophagus::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Sarcophagus);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasShield);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Sarcophagus);
}
