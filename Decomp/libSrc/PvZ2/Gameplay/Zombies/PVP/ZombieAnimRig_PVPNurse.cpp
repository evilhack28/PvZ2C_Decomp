//
//  ZombieAnimRig_PVPNurse.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPNurse.h"

ZombieAnimRig_PVPNurse::ZombieAnimRig_PVPNurse()
{
}

ZombieAnimRig_PVPNurse::~ZombieAnimRig_PVPNurse()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_PVPNurse);

bool ZombieAnimRig_PVPNurse::StartTreat(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("attack", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}
