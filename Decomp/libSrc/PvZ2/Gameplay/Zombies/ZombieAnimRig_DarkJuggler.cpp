//
//  ZombieAnimRig_DarkJuggler.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDarkJuggler.h"

ZombieAnimRig_DarkJuggler::ZombieAnimRig_DarkJuggler()
{
	m_DesireWalk = 0;
}

ZombieAnimRig_DarkJuggler::~ZombieAnimRig_DarkJuggler()
{
}

const std::vector<std::string>& ZombieAnimRig_DarkJuggler::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"Dark_Jester_skull_01",
		"zombie_pros_jaw",
		"zombie_pros_skull_01",
		"zombie_jaw",
		"pupil");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkJuggler::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_arm_outer_lower",
		"zombie_pros_hand_outer_01",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkJuggler::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_pros_arm_outer_upper_01",
		"zombie_pros_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DarkJuggler);

void ZombieAnimRig_DarkJuggler::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_DarkJuggler);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_DesireWalk);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_DarkJuggler);
}
