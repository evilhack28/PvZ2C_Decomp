//
//  ZombieWolfBoss.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePropertySheet.h"
#include "ZombieWolfBoss.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieWolfBoss);

void ZombieWolfBoss::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieWolfBoss);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieTowerDefendBasic);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_nextSkillTime);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_canTakeSkill);
		REFLECTION_CLASSBUILDER_FIELD(int, m_toState);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<std::string>, m_skills);
	REFLECTION_CLASSBUILDER_END(ZombieWolfBoss);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(WolfBossIntro, ZS_WOLFBOSS_INTRO);
		STATEMACHINE_BUILDER_ADDSTATE(WolfBossFire, ZS_WOLFBOSS_FIRE);
		STATEMACHINE_BUILDER_ADDSTATE(WolfBossBlow, ZS_WOLFBOSS_BLOW);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieWolfBossProps);

void ZombieWolfBossProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieWolfBossProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieWolfBossProps);
}
