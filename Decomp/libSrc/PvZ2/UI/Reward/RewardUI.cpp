//
//  RewardUI.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "RewardUI.h"
#include "StateMachineTableBuilder.h"

RewardUI::~RewardUI()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(RewardUI);

void RewardUI::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(RewardUI);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(RtObject);

	REFLECTION_CLASSBUILDER_END(RewardUI);

	STATEMACHINE_BUILDER_BEGIN(RewardAniState);
		STATEMACHINE_BUILDER_ADDSTATE(Init, REWARD_ANI_STATE_Init);
		STATEMACHINE_BUILDER_ADDSTATE(Update, REWARD_ANI_STATE_Update);
		STATEMACHINE_BUILDER_ADDSTATE(End, REWARD_ANI_STATE_End);
	STATEMACHINE_BUILDER_END();
}
