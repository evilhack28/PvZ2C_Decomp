//
//  VaseBreakerFlowAction.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "VaseBreakerFlowModule.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(VaseBreakerFlowAction);

void VaseBreakerFlowAction::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(VaseBreakerFlowAction);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GameObject);

	REFLECTION_CLASSBUILDER_END(VaseBreakerFlowAction);
}
