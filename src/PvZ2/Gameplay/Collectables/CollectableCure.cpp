//
//  CollectableCure.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableCure.h"
#include "Collectable.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableCure);

RT_CLASS_IMPLEMENT(CollectableCureType);

void CollectableCureType::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableCureType);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CollectableType);

		REFLECTION_CLASSBUILDER_FIELD(int, CureValue);
	REFLECTION_CLASSBUILDER_END(CollectableCureType);
}

void CollectableCure::onUpdate()
{
	Collectable::onUpdate();
}
