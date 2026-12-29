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
