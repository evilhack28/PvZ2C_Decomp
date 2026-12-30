//
//  ZombieAnimRig_FairyTaleWitch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieFairyTaleWitch.h"

ZombieAnimRig_FairyTaleWitch::ZombieAnimRig_FairyTaleWitch()
{
}

ZombieAnimRig_FairyTaleWitch::~ZombieAnimRig_FairyTaleWitch()
{
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleWitch::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_skull",
		"zombie_egyptflag_jaw",
		"zombie_pupil",
		"wizard_beard_tip");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleWitch::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_hand_outer",
		"zombie_egyptflag_arm_outer_lower");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_FairyTaleWitch::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_egyptflag_arm_outer_upper",
		"zombie_egyptflag_arm_outer_upper_02");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_FairyTaleWitch);

bool ZombieAnimRig_FairyTaleWitch::StartCasting(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("SHEEP", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}
