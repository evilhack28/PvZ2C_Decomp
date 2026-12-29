//
//  ZombieAnimRig_Piano.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Piano.h"
#include "ReflectionBuilder.h"

bool ZombieAnimRig_Piano::PlayEat()
{
	return true;
}

RT_CLASS_IMPLEMENT(ZombieAnimRig_Piano);

void ZombieAnimRig_Piano::onPianoPlayAnimationEnd(const std::string& i_arg)
{
	ZombieAnimRig_Piano::choosePianoPlayingAnimation();
}
