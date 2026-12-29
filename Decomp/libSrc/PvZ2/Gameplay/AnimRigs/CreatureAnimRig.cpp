//
//  CreatureAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CreatureAnimRig.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CreatureAnimRig);

void CreatureAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CreatureAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_state);
		REFLECTION_CLASSBUILDER_FIELD(std::string, m_groundTrackName);
	REFLECTION_CLASSBUILDER_END(CreatureAnimRig);
}

void CreatureAnimRig::onAnimSequenceContinued()
{
}

void CreatureAnimRig::SetGroundTrackName(const std::string& i_groundTrackName)
{
	m_groundTrackName = i_groundTrackName;
}

const std::string CreatureAnimRig::getIdleAnimationName()
{
	return "idle";
}

const std::string CreatureAnimRig::getWalkAnimationName()
{
	return "walk";
}

const std::string CreatureAnimRig::getMeleeAnimationName()
{
	return "melee";
}

bool CreatureAnimRig::IsPlaying(CreatureAnimRigState i_animHandle)
{
	return m_state == i_animHandle;
}
