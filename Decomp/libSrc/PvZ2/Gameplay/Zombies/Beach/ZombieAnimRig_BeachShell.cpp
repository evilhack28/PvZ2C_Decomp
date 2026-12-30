//
//  ZombieAnimRig_BeachShell.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachShell.h"

ZombieAnimRig_BeachShell::ZombieAnimRig_BeachShell()
{
	m_inWater = 1;
	m_shellDamageIndex = 0;
}

ZombieAnimRig_BeachShell::~ZombieAnimRig_BeachShell()
{
}

const std::vector<std::string>& ZombieAnimRig_BeachShell::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_skull", "zombie_jaw", "zombie_pupil", "zombie_hair");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachShell::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_arm_outer_lower",
		"zombie_hand_outer_01",
		"zombie_hand_outer_02",
		"zombie_hand_outer_03");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachShell::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "zombie_arm_outer_upper", "zombie_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_BeachShell::GetShellLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "shell_1", "shell_2", "shell_3");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_BeachShell);

void ZombieAnimRig_BeachShell::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_BeachShell);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_inWater);
		REFLECTION_CLASSBUILDER_FIELD(int, m_shellDamageIndex);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_BeachShell);
}

void ZombieAnimRig_BeachShell::SetShellDamageIndex(int context)
{
	if (m_shellDamageIndex != context)
	{
		m_shellDamageIndex = context;
		UpdateShellLayerVisibility();
	}
}

const std::string ZombieAnimRig_BeachShell::getAttackAnimationName()
{
	return "attack_shell";
}
