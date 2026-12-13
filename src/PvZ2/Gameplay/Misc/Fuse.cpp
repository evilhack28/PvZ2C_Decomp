//
//  Fuse.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Fuse.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(Fuse);

void Fuse::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Fuse);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(BoardEntity);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<GridItemFlame>, m_flame);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<PopAnimRig>, m_fuseBallPopAnimRig);
	REFLECTION_CLASSBUILDER_END(Fuse);

	STATEMACHINE_BUILDER_BEGIN(FuseState);
		STATEMACHINE_BUILDER_ADDSTATE(INIT, FuseState_INIT);
		STATEMACHINE_BUILDER_ADDSTATE(PAVE, FuseState_PAVE);
		STATEMACHINE_BUILDER_ADDSTATE(READY, FuseState_READY);
		STATEMACHINE_BUILDER_ADDSTATE(LIT, FuseState_LIT);
	STATEMACHINE_BUILDER_END();
}
