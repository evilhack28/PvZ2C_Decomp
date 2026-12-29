//
//  ZombieGargantuarMech.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieGargantuarMech.h"
#include "ZombiePropertySheet.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieGargantuarMech);

RT_CLASS_IMPLEMENT(ZombieGargantuarMechProps);

void ZombieGargantuarMechProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieGargantuarMechProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieGargantuarProps);

	REFLECTION_CLASSBUILDER_END(ZombieGargantuarMechProps);
}
