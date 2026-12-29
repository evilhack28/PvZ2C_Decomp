//
//  ZombiePVPSkill_Rage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPSkill_Rage.h"
#include "ReflectionBuilder.h"

ZombiePVPSkill_Rage::ZombiePVPSkill_Rage()
{
	m_endTime = PVZ_EOT();
}

ZombiePVPSkill_Rage::~ZombiePVPSkill_Rage()
{
}

RT_CLASS_IMPLEMENT(ZombiePVPSkill_Rage);

RT_CLASS_IMPLEMENT(ZombiePVPSkillRageProps);

void ZombiePVPSkillRageProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPSkillRageProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePVPSkillProps);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<float>, SpeedScale);
	REFLECTION_CLASSBUILDER_END(ZombiePVPSkillRageProps);
}
