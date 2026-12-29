//
//  NewPVPSeedBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "NewPVPDataPackets.h"
#include "NewPVPSeedBankModule.h"
#include "ReflectionBuilder.h"

NewPVPSeedBank::~NewPVPSeedBank()
{
}

RT_CLASS_IMPLEMENT(NewPVPSeedBank);

void NewPVPSeedBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPSeedBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(SeedBankNew);

	REFLECTION_CLASSBUILDER_END(NewPVPSeedBank);
}

int NewPVPSeedBank::getButtonAt(int i_arg0, int i_arg1)
{
	return false;
}
