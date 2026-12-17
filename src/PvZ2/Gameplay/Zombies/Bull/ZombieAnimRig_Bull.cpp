//
//  ZombieAnimRig_Bull.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Bull.h"

ZombieAnimRig_Bull::ZombieAnimRig_Bull()
{
	m_running = 0;
}

ZombieAnimRig_Bull::~ZombieAnimRig_Bull()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Bull);

void ZombieAnimRig_Bull::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Bull);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_running);
	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Bull);
}

const bool ZombieAnimRig_Bull::getDieShouldBlend()
{
	return false;
}

void ZombieAnimRig_Bull::SetRunning(bool i_running)
{
	m_running = i_running;
}

bool ZombieAnimRig_Bull::PlayPawing(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("bull stamp", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

bool ZombieAnimRig_Bull::PlayPreRun(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("bull run lead in", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

bool ZombieAnimRig_Bull::PlayRearing(PopAnimRig::AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("bull jump back", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

const std::string ZombieAnimRig_Bull::getDieAnimationName()
{
	return "bull die";
}

const std::string ZombieAnimRig_Bull::getEatAnimationName()
{
	return "bull eat";
}

const std::string ZombieAnimRig_Bull::getIdleAnimationName()
{
	return "bull idle";
}

const std::string ZombieAnimRig_Bull::getWalkAnimationName()
{
	const char* aName;
	if (m_running)
		aName = "bull run";
	else
		aName = "bull walk";

	return aName;
}
