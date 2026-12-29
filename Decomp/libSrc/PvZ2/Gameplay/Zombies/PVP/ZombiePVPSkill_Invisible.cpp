//
//  ZombiePVPSkill_Invisible.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPSkill_Invisible.h"
#include "ReflectionBuilder.h"

ZombiePVPSkill_Invisible::ZombiePVPSkill_Invisible()
{
	m_endTime = PVZ_EOT();
}

ZombiePVPSkill_Invisible::~ZombiePVPSkill_Invisible()
{
}

ZombiePVPSkillInvisibleProps::ZombiePVPSkillInvisibleProps()
{
}

RT_CLASS_IMPLEMENT(ZombiePVPSkill_Invisible);

RT_CLASS_IMPLEMENT(ZombiePVPSkillInvisibleProps);

void ZombiePVPSkillInvisibleProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPSkillInvisibleProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePVPSkillProps);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<float>, SkillTime);
	REFLECTION_CLASSBUILDER_END(ZombiePVPSkillInvisibleProps);
}
