//
//  ZombieAnimRig_ExplosionProofPolice.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieExplosionProofPolice.h"

ZombieAnimRig_ExplosionProofPolice::ZombieAnimRig_ExplosionProofPolice()
{
}

ZombieAnimRig_ExplosionProofPolice::~ZombieAnimRig_ExplosionProofPolice()
{
}

#include "ZombieAnimRig_Basic.h"
void ZombieAnimRig_ExplosionProofPolice::onPopAnimInitialized()
{
	 ZombieAnimRig_Basic::onPopAnimInitialized();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_ExplosionProofPolice);

const std::string ZombieAnimRig_ExplosionProofPolice::getAttackAnimationName()
{
	return "attack2";
}

const std::string ZombieAnimRig_ExplosionProofPolice::getEatAnimationName()
{
	return "eat";
}

const std::string ZombieAnimRig_ExplosionProofPolice::getRangedAttackAnimationName()
{
	return "attack3";
}
