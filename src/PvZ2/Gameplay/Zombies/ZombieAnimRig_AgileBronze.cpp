//
//  ZombieAnimRig_AgileBronze.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_AgileBronze.h"

ZombieAnimRig_AgileBronze::ZombieAnimRig_AgileBronze()
{
}

ZombieAnimRig_AgileBronze::~ZombieAnimRig_AgileBronze()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_AgileBronze);

void ZombieAnimRig_AgileBronze::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_AgileBronze);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_AgileBronze);
}

std::string ZombieAnimRig_AgileBronze::GetJumpLabel() const
{
	return "jump";
}

std::string ZombieAnimRig_AgileBronze::GetDebutLabel() const
{
	return "props debut";
}

std::string ZombieAnimRig_AgileBronze::GetLandingLabel() const
{
	return "landing";
}

std::string ZombieAnimRig_AgileBronze::GetLandingOverLabel() const
{
	return "land_over";
}

std::string ZombieAnimRig_AgileBronze::GetReadyToJumpLabel() const
{
	return "jump_ready";
}
