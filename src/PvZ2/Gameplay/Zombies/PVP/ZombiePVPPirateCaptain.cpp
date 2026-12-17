//
//  ZombiePVPPirateCaptain.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPPirateCaptain.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPPirateCaptain);

RT_CLASS_IMPLEMENT(ZombiePvpPirateCaptainProps);

void ZombiePvpPirateCaptainProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePvpPirateCaptainProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombiePvpPirateCaptainProps);
}
