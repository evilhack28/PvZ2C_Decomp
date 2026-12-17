//
//  ZombiePVPChicken.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPChickenFarmer.h"
#include "ReflectionBuilder.h"

ZombiePVPChicken::ZombiePVPChicken()
{
	m_bSlowMove = 0;
}

RT_CLASS_IMPLEMENT(ZombiePVPChicken);

void ZombiePVPChicken::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPChicken);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieChicken);

	REFLECTION_CLASSBUILDER_END(ZombiePVPChicken);
}

void ZombiePVPChicken::CreateZombieLevelEffect(bool i_arg)
{
}
