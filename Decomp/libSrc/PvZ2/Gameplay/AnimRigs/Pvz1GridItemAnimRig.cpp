//
//  Pvz1GridItemAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "PVZ1WhackZombieModule.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(Pvz1GridItemAnimRig);

void Pvz1GridItemAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Pvz1GridItemAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GravestoneAnimRig);

	REFLECTION_CLASSBUILDER_END(Pvz1GridItemAnimRig);
}

void Pvz1GridItemAnimRig::SetDamageState(int i_arg0, bool i_arg1)
{
}
