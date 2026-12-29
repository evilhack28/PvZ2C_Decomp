//
//  ZombieBeachSnorkel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieBeachSnorkel.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBeachSnorkel);

void ZombieBeachSnorkel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBeachSnorkel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_isSubmerged);
	REFLECTION_CLASSBUILDER_END(ZombieBeachSnorkel);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(SnorkelSubmerge, ZS_SNORKEL_Submerge);
		STATEMACHINE_BUILDER_ADDSTATE(SnorkelEmerge, ZS_SNORKEL_Emerge);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieBeachSnorkelProps);

void ZombieBeachSnorkelProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieBeachSnorkelProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieBeachSnorkelProps);
}

ZombieBeachSnorkel::ZombieBeachSnorkel()
{
	m_isSubmerged = 0;
}
