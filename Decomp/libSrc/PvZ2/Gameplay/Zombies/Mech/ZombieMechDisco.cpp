//
//  ZombieMechDisco.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieMechDisco.h"
#include "ZombiePropertySheet.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieMechDisco);

RT_CLASS_IMPLEMENT(ZombieMechDiscoProps);

void ZombieMechDiscoProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieMechDiscoProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieMechProps);

		REFLECTION_CLASSBUILDER_FIELD(std::string, SoundOnSummon);
	REFLECTION_CLASSBUILDER_END(ZombieMechDiscoProps);
}
