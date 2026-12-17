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
