//
//  ZombieTargetGargantuar.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePropertySheet.h"
#include "ZombieTargetGargantuar.h"
#include "StateMachineTableBuilder.h"

ZombieTargetGargantuarProps::~ZombieTargetGargantuarProps()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieTargetGargantuar);

void ZombieTargetGargantuar::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieTargetGargantuar);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieTarget);

		REFLECTION_CLASSBUILDER_FIELD(int, m_iAttackCount);
	REFLECTION_CLASSBUILDER_END(ZombieTargetGargantuar);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(SpecialAttack, ZS_TARGET_SpecialAttack);
		STATEMACHINE_BUILDER_ADDSTATE(SpecialAttackGap, ZS_TARGET_SpecialAttackGap);
		STATEMACHINE_BUILDER_ADDSTATE(SpecialAttackReady, ZS_TARGET_SpecialAttackReady);
		STATEMACHINE_BUILDER_ADDSTATE(Weak, ZS_TARGET_Weak);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieTargetGargantuarProps);

void ZombieTargetGargantuarProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieTargetGargantuarProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(std::string, ImpType);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<std::string>, ProjectileLayersToHide);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, ImpSpawnOffset);
	REFLECTION_CLASSBUILDER_END(ZombieTargetGargantuarProps);
}

ZombieTargetGargantuar::ZombieTargetGargantuar()
{
	m_iAttackCount = 0;
}

ZombieTargetGargantuar::~ZombieTargetGargantuar()
{
}
