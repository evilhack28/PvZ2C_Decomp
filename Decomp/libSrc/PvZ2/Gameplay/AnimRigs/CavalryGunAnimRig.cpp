//
//  CavalryGunAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieCavalry.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CavalryGunAnimRig);

void CavalryGunAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CavalryGunAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GravestoneAnimRig);

	REFLECTION_CLASSBUILDER_END(CavalryGunAnimRig);
}

void CavalryGunAnimRig::PlayStationary()
{
	PlayAndStop("undamaged");
}

void CavalryGunAnimRig::PlayFlip()
{
	PlayAndStop("animation");
}
