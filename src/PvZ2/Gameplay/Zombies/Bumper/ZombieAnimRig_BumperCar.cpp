//
//  ZombieAnimRig_BumperCar.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBumperCar.h"

ZombieAnimRig_BumperCar::ZombieAnimRig_BumperCar()
{
}

ZombieAnimRig_BumperCar::~ZombieAnimRig_BumperCar()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_BumperCar);

void ZombieAnimRig_BumperCar::PlayNormal()
{
	PlayAndContinue("enter");
}

void ZombieAnimRig_BumperCar::PlaySpinning()
{
	PlayAndContinue("spin_loop");
}

void ZombieAnimRig_BumperCar::PlayBumpingBack()
{
	PlayAndContinue("enter");
}

const std::string ZombieAnimRig_BumperCar::getIdleAnimationName()
{
	return "enter";
}

const std::string ZombieAnimRig_BumperCar::getWalkAnimationName()
{
	return "enter";
}
