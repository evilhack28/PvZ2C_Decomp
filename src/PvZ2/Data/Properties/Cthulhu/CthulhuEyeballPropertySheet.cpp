//
//  CthulhuEyeballPropertySheet.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "CthulhuSubSystem.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CthulhuEyeballPropertySheet);

void CthulhuEyeballPropertySheet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CthulhuEyeballPropertySheet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CthulhuPropertySheet);

	REFLECTION_CLASSBUILDER_END(CthulhuEyeballPropertySheet);
}
