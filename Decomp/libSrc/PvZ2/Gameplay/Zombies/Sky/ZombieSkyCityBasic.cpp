//
//  ZombieSkyCityBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieSkyCityBasic.h"

ZombieSkyCityBasic::~ZombieSkyCityBasic()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieSkyCityBasic);

#include "Zombie.h"
void ZombieSkyCityBasic::onZombieInitialize()
{
	 Zombie::onZombieInitialize();
}

#include "Zombie.h"
void ZombieSkyCityBasic::onUpdate()
{
	 Zombie::onUpdate();
}

std::string ZombieSkyCityBasic::getAshPAMName() const
{
	return "POPANIM_EFFECTS_ZOMBIE_SKYCITY_ASH";
}
