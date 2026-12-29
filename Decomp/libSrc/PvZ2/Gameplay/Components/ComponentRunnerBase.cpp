//
//  ComponentRunnerBase.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ComponentBase.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT_ABSTRACT(ComponentRunnerBase);

void ComponentRunnerBase::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ComponentRunnerBase);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ComponentBase);

	REFLECTION_CLASSBUILDER_END(ComponentRunnerBase);
}
