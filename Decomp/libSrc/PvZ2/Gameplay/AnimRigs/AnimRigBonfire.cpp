//
//  AnimRigBonfire.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "KongmingLantern.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(AnimRigBonfire);

void AnimRigBonfire::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(AnimRigBonfire);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

	REFLECTION_CLASSBUILDER_END(AnimRigBonfire);
}
