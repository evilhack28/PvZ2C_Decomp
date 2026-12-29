//
//  BackpackAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieLostCityImpPorter.h"
#include "ReflectionBuilder.h"

BackpackAnimRig::BackpackAnimRig()
{
	m_inIntroAnim = 0;
	m_isDying = 0;
}

RT_CLASS_IMPLEMENT(BackpackAnimRig);

void BackpackAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BackpackAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GravestoneAnimRig);

	REFLECTION_CLASSBUILDER_END(BackpackAnimRig);
}
