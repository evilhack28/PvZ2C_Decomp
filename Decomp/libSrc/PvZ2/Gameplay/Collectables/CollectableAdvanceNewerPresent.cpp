//
//  CollectableAdvanceNewerPresent.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectablePresent.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableAdvanceNewerPresent);

void CollectableAdvanceNewerPresent::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableAdvanceNewerPresent);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Collectable);

	REFLECTION_CLASSBUILDER_END(CollectableAdvanceNewerPresent);
}
