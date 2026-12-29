//
//  ZombieMonkNunchaku.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMonkNunchaku.h"
#include "ZombiePropertySheet.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkNunchaku);

void ZombieMonkNunchaku::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkNunchaku);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieHammer);

	REFLECTION_CLASSBUILDER_END(ZombieMonkNunchaku);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Block_Return, ZS_Hammer_Block_Return);
		STATEMACHINE_BUILDER_ADDSTATE(Throw, ZS_Nunchaku_Throw);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMonkNunchakuProps);

void ZombieMonkNunchakuProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMonkNunchakuProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieHammerProps);

	REFLECTION_CLASSBUILDER_END(ZombieMonkNunchakuProps);
}
