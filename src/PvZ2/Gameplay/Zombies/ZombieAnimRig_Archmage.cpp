//
//  ZombieAnimRig_Archmage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieArchmage.h"

ZombieAnimRig_Archmage::ZombieAnimRig_Archmage()
{
}

ZombieAnimRig_Archmage::~ZombieAnimRig_Archmage()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Archmage);

bool ZombieAnimRig_Archmage::StartHypnotize(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("sheep", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}
