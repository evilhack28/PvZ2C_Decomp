//
//  ZombiePVPSkill_Aid.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPSkill_Aid.h"
#include "ReflectionBuilder.h"

ZombiePVPSkill_Aid::ZombiePVPSkill_Aid()
{
	m_isDrop = 0;
	m_endTime = PVZ_EOT();
}

ZombiePVPSkill_Aid::~ZombiePVPSkill_Aid()
{
}

RT_CLASS_IMPLEMENT(ZombiePVPSkill_Aid);

RT_CLASS_IMPLEMENT(ZombiePVPSkillAidProps);

void ZombiePVPSkillAidProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPSkillAidProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePVPSkillProps);

		REFLECTION_CLASSBUILDER_FIELD(float, SkillTime);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<float>, AddHitpoints);
	REFLECTION_CLASSBUILDER_END(ZombiePVPSkillAidProps);
}
