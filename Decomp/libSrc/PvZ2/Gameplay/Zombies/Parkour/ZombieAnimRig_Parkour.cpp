//
//  ZombieAnimRig_Parkour.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieParkour.h"

ZombieAnimRig_Parkour::ZombieAnimRig_Parkour()
{
}

ZombieAnimRig_Parkour::~ZombieAnimRig_Parkour()
{
}

const std::vector<std::string>& ZombieAnimRig_Parkour::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_troglobite_arm_outer_upper",
		"zombie_troglobite_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Parkour::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"_zombie_head_idle",
		"zombie_troglobite_head",
		"zombie_troglobite_jaw",
		"zombie_troglobite_skull",
		"zombie_troglobite_skull_jump"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Parkour::getArmLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"zombie_troglobite_arm_outer_lower",
		"zombie_troglobite_hand_outer",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02"
	};
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Parkour);

void ZombieAnimRig_Parkour::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Parkour);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Basic);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Parkour);
}

#include "ZombieAnimRig_Basic.h"
void ZombieAnimRig_Parkour::onPopAnimInitialized()
{
	 ZombieAnimRig_Basic::onPopAnimInitialized();
}

bool ZombieAnimRig_Parkour::PlayTackling(std::string animation, PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	return PlayAndStop(animation, SELECT_EXACT, i_onAnimStopped) != -1;
}

bool ZombieAnimRig_Parkour::PlayRunning()
{
	return PlayAndContinue("run") != -1;
}
