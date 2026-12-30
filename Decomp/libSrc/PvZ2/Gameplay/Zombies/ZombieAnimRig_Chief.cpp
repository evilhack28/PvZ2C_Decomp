//
//  ZombieAnimRig_Chief.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieIceAgeChief.h"

ZombieAnimRig_Chief::ZombieAnimRig_Chief()
{
}

ZombieAnimRig_Chief::~ZombieAnimRig_Chief()
{
}

const std::vector<std::string>& ZombieAnimRig_Chief::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_upper",
		"zombie_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Chief::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"zombie_troglobite_head_walk",
		"zombie_troglobite_head",
		"zombie_troglobite_eat",
		"zombie_troglobite_walk_jaw",
		"zombie_troglobite_skull"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Chief::getArmLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"zombie_troglobite_arm_outer_lower",
		"zombie_troglobite_hand_outer",
		"zombie_troglobite_hand_oute_push",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02"
	};
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Chief);

void ZombieAnimRig_Chief::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Chief);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Chief);
}

bool ZombieAnimRig_Chief::PlaySpawnWind(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("freezing", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}
