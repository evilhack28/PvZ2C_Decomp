//
//  ZombieAnimRig_GeneralBase.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGeneralBase.h"

ZombieAnimRig_GeneralBase::ZombieAnimRig_GeneralBase()
{
}

ZombieAnimRig_GeneralBase::~ZombieAnimRig_GeneralBase()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_GeneralBase);

const std::string ZombieAnimRig_GeneralBase::getRangedAttackAnimationName()
{
	return "TOSS";
}
