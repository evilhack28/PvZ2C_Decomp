//
//  PennyPerkSunBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "BasicPerks.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(PennyPerkSunBank);

void PennyPerkSunBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PennyPerkSunBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PennyPerk);

	REFLECTION_CLASSBUILDER_END(PennyPerkSunBank);
}
