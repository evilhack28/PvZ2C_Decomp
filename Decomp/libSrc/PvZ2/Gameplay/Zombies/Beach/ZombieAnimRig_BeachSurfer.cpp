//
//  ZombieAnimRig_BeachSurfer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachSurfer.h"

ZombieAnimRig_BeachSurfer::ZombieAnimRig_BeachSurfer()
{
	m_hasSurfboard = 1;
}

ZombieAnimRig_BeachSurfer::~ZombieAnimRig_BeachSurfer()
{
}

const std::vector<std::string>& ZombieAnimRig_BeachSurfer::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_skull",
		"zombie_hair1",
		"zombie_hair2",
		"zombie_hair3",
		"zombie_hair4",
		"zombie_jaw",
		"zombie_hair",
		"zombie_skull_surf",
		"zombiehair_5");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachSurfer::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachSurfer::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_BeachSurfer);

void ZombieAnimRig_BeachSurfer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_BeachSurfer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_hasSurfboard);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_BeachSurfer);
}
