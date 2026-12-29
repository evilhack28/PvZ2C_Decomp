//
//  GridItemSchoolBusAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "GridItemSchoolBus.h"

GridItemSchoolBusAnimRig::~GridItemSchoolBusAnimRig()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridItemSchoolBusAnimRig);

void GridItemSchoolBusAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridItemSchoolBusAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

	REFLECTION_CLASSBUILDER_END(GridItemSchoolBusAnimRig);
}

void GridItemSchoolBusAnimRig::PlayBrokenMove()
{
	PlayAndContinue("walk2");
}

void GridItemSchoolBusAnimRig::PlayMove()
{
	PlayAndContinue("walk");
}
