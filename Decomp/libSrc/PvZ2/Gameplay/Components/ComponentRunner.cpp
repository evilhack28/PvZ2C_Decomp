//
//  ComponentRunner.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ComponentBase.h"
#include "ReflectionBuilder.h"

ComponentRunner::ComponentRunner()
{
}

RT_CLASS_IMPLEMENT(ComponentRunner);

void ComponentRunner::onBegin()
{
}

void ComponentRunner::onUpdate()
{
	ComponentRunner::processActions();
}
