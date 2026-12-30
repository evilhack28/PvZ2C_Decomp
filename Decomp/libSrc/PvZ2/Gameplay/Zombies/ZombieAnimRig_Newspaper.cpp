//
//  ZombieAnimRig_Newspaper.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernNewspaper.h"

ZombieAnimRig_Newspaper::ZombieAnimRig_Newspaper()
{
}

ZombieAnimRig_Newspaper::~ZombieAnimRig_Newspaper()
{
}

const std::vector<std::string>& ZombieAnimRig_Newspaper::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_skull",
		"zombie_jaw",
		"_zombie_glasses",
		"_zombie_hair",
		"zombie_brow");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Newspaper::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03",
		"_zombie_newspaper_hand");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Newspaper::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Newspaper);

void ZombieAnimRig_Newspaper::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Newspaper);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasNewspaper);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Newspaper);
}

const std::string ZombieAnimRig_Newspaper::getIdleAnimationName()
{
	return "idle_newspaper";
}
