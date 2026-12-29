//
//  GridItemSummerFireworksAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "GridItemSummerFireworks.h"

GridItemSummerFireworksAnimRig::GridItemSummerFireworksAnimRig()
{
}

GridItemSummerFireworksAnimRig::~GridItemSummerFireworksAnimRig()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridItemSummerFireworksAnimRig);

void GridItemSummerFireworksAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridItemSummerFireworksAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PopAnimRig);

	REFLECTION_CLASSBUILDER_END(GridItemSummerFireworksAnimRig);
}

const std::string GridItemSummerFireworksAnimRig::getIdleAnimName()
{
	return "idle";
}

const std::string GridItemSummerFireworksAnimRig::getAppearAnimName()
{
	return "enter";
}

const std::string GridItemSummerFireworksAnimRig::getActivatedAnimName()
{
	return "burn";
}

const std::string GridItemSummerFireworksAnimRig::getExplodeAnimName()
{
	return "hit3";
}

const std::string GridItemSummerFireworksAnimRig::getIdleOutAnimName()
{
	return "hit2";
}

const std::string GridItemSummerFireworksAnimRig::getSmokingAnimName()
{
	return "hit2";
}

const std::string GridItemSummerFireworksAnimRig::getSmokeStartAnimName()
{
	return "hit1";
}
