//
//  ZombieWithPushingActionAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieWithPushingAction.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieWithPushingActionAnimRig);

void ZombieWithPushingActionAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieWithPushingActionAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_startPush);
	REFLECTION_CLASSBUILDER_END(ZombieWithPushingActionAnimRig);
}

void ZombieWithPushingActionAnimRig::onPopAnimInitialized()
{
	ZombieAnimRig::onPopAnimInitialized();
	SetLayerVisibility("ice_block_full", false);
}
