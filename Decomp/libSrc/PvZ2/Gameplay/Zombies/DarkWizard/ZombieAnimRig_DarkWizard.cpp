//
//  ZombieAnimRig_DarkWizard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_DarkWizard.h"

ZombieAnimRig_DarkWizard::ZombieAnimRig_DarkWizard()
{
}

ZombieAnimRig_DarkWizard::~ZombieAnimRig_DarkWizard()
{
}

const std::vector<std::string>& ZombieAnimRig_DarkWizard::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_skull",
		"zombie_egyptflag_jaw",
		"zombie_pupil",
		"wizard_beard_tip");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkWizard::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_hand_outer",
		"zombie_egyptflag_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_DarkWizard::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_arm_outer_upper",
		"zombie_egyptflag_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_DarkWizard);

bool ZombieAnimRig_DarkWizard::StartCasting(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("SHEEP", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}
