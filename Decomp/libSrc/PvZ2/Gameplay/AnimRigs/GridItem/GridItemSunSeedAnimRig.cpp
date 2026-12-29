//
//  GridItemSunSeedAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "Plant_Sunflower.h"

GridItemSunSeedAnimRig::GridItemSunSeedAnimRig()
{
}

GridItemSunSeedAnimRig::~GridItemSunSeedAnimRig()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridItemSunSeedAnimRig);

void GridItemSunSeedAnimRig::PlayIdle()
{
	PlayAndContinue("idle");
}
