//
//  GridItemDuskSeedAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "Plant_Dusklobber.h"

GridItemDuskSeedAnimRig::GridItemDuskSeedAnimRig()
{
}

GridItemDuskSeedAnimRig::~GridItemDuskSeedAnimRig()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridItemDuskSeedAnimRig);

void GridItemDuskSeedAnimRig::PlayBinded()
{
	PlayAndContinue("bind");
}

int GridItemDuskSeedAnimRig::CalcDamageStateCount()
{
	return CalcAnimVariationCount("damage");
}
