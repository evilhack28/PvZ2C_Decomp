//
//  ZombieAnimRig_ModernAllStar.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieModernAllStar.h"

ZombieAnimRig_ModernAllStar::ZombieAnimRig_ModernAllStar()
{
}

ZombieAnimRig_ModernAllStar::~ZombieAnimRig_ModernAllStar()
{
}

const std::vector<std::string>& ZombieAnimRig_ModernAllStar::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_upper",
		"zombie_troglobite_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ModernAllStar::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"allstar_head_helmet_particle",
		"_zombie_head_idle",
		"_zombie_head_particle",
		"_zombie_head_eat",
		"zombie_jaw",
		"zombie_pupil",
		"zombie_skull",
		"particle_head"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ModernAllStar::getArmLayerNames()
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

RT_CLASS_IMPLEMENT(ZombieAnimRig_ModernAllStar);

void ZombieAnimRig_ModernAllStar::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_ModernAllStar);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_ModernAllStar);
}

bool ZombieAnimRig_ModernAllStar::PlayRunning()
{
	return PlayAndContinue("run") != -1;
}
