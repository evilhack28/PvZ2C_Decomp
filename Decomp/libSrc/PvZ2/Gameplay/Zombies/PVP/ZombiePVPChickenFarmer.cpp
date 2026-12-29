//
//  ZombiePVPChickenFarmer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPChickenFarmer.h"
#include "StateMachineTableBuilder.h"

ZombiePVPChickenFarmerProps::ZombiePVPChickenFarmerProps()
{
}

ZombiePVPChickenFarmerProps::~ZombiePVPChickenFarmerProps()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPChickenFarmer);

void ZombiePVPChickenFarmer::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPChickenFarmer);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieChickenFarmer);

	REFLECTION_CLASSBUILDER_END(ZombiePVPChickenFarmer);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Spawn, ZS_PVP_CF_SPAWN);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPChickenFarmerProps);

void ZombiePVPChickenFarmerProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPChickenFarmerProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieChickenFarmerProps);

		REFLECTION_CLASSBUILDER_FIELD(std::string, ActiveChickenTypeName);
	REFLECTION_CLASSBUILDER_END(ZombiePVPChickenFarmerProps);
}

ZombiePVPChickenFarmer::ZombiePVPChickenFarmer()
{
}

ZombiePVPChickenFarmer::~ZombiePVPChickenFarmer()
{
}
