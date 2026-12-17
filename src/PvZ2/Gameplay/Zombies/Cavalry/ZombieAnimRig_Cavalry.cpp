//
//  ZombieAnimRig_Cavalry.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCavalry.h"

ZombieAnimRig_Cavalry::ZombieAnimRig_Cavalry()
{
	m_running = 0;
}

ZombieAnimRig_Cavalry::~ZombieAnimRig_Cavalry()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Cavalry);

void ZombieAnimRig_Cavalry::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Cavalry);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_running);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Cavalry);
}

void ZombieAnimRig_Cavalry::SetRunning(bool i_running)
{
	m_running = i_running;
}

bool ZombieAnimRig_Cavalry::PlayPawing(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("bull stamp", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

bool ZombieAnimRig_Cavalry::PlayRearing(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("bull jump back", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

const std::string ZombieAnimRig_Cavalry::getDieAnimationName()
{
	return "bull die";
}

const std::string ZombieAnimRig_Cavalry::getEatAnimationName()
{
	return "bull eat";
}

const std::string ZombieAnimRig_Cavalry::getIdleAnimationName()
{
	return "bull idle";
}

const std::string ZombieAnimRig_Cavalry::getWalkAnimationName()
{
	const char* aName;
	if (m_running)
		aName = "bull run";
	else
		aName = "bull walk";

	return aName;
}
