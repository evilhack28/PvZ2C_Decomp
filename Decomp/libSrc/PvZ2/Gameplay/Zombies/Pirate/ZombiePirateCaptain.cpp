//
//  ZombiePirateCaptain.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePirateCaptain.h"
#include "ZombiePropertySheet.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePirateCaptain);

RT_CLASS_IMPLEMENT(ZombiePirateCaptainProps);

void ZombiePirateCaptainProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePirateCaptainProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombiePirateCaptainProps);
}
