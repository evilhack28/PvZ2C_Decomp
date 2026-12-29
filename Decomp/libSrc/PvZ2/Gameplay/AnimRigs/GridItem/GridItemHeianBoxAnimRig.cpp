//
//  GridItemHeianBoxAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "GridItemHeianBox.h"

GridItemHeianBoxAnimRig::GridItemHeianBoxAnimRig()
{
}

GridItemHeianBoxAnimRig::~GridItemHeianBoxAnimRig()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridItemHeianBoxAnimRig);

void GridItemHeianBoxAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridItemHeianBoxAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

	REFLECTION_CLASSBUILDER_END(GridItemHeianBoxAnimRig);
}

const std::string GridItemHeianBoxAnimRig::getActivatedAnimName()
{
	return "idle";
}

const std::string GridItemHeianBoxAnimRig::getDisabledAnimName()
{
	return "sleep";
}

const std::string GridItemHeianBoxAnimRig::getDisablingAnimName()
{
	return "off";
}

const std::string GridItemHeianBoxAnimRig::getActivatingAnimName()
{
	return "on";
}
