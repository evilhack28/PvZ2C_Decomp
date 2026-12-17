//
//  ZombiePVPSkill.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPSkill.h"
#include "StateMachineTableBuilder.h"

ZombiePVPSkillProps::~ZombiePVPSkillProps()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPSkill);

void ZombiePVPSkill::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPSkill);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

	REFLECTION_CLASSBUILDER_END(ZombiePVPSkill);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Playing, ZS_PVPSkill_Playing);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPSkillProps);

void ZombiePVPSkillProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPSkillProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(int, SkillScope);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<float>, ReduceCost);
	REFLECTION_CLASSBUILDER_END(ZombiePVPSkillProps);
}

class   BoardEntity* ZombiePVPSkill::findTarget()
{
	return NULL;
}

#include "Zombie.h"
void ZombiePVPSkill::onZombieInitialize()
{
	 Zombie::onZombieInitialize();
}

void ZombiePVPSkill::onExitState_Playing(ZombieState i_newState)
{
}

void ZombiePVPSkill::updateState_Playing()
{
}

void ZombiePVPSkill::onEnterState_Playing(ZombieState i_oldState)
{
}

void ZombiePVPSkill::CreateArenaSpawnEffect()
{
}

void ZombiePVPSkill::CreateZombieLevelEffect(bool i_street)
{
}

#include "Zombie.h"
void ZombiePVPSkill::onUpdate()
{
	 Zombie::onUpdate();
}

bool ZombiePVPSkill::ShouldDrawShadow() const
{
	return false;
}

ZombiePVPSkill::ZombiePVPSkill()
{
}

ZombiePVPSkill::~ZombiePVPSkill()
{
}

int ZombiePVPSkillProps::GetMaxLevel()
{
	return static_cast<int>(UpgradeBaseLevel.size());
}
