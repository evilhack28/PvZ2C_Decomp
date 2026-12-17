//
//  BasicZombieWeights.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieType.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(BasicZombieWeights);

void BasicZombieWeights::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(BasicZombieWeights);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ObjectTypeDescriptor);

		REFLECTION_CLASSBUILDER_FIELD(std::string, ZombieTypeName);
		REFLECTION_CLASSBUILDER_FIELD(int, Weight);
	REFLECTION_CLASSBUILDER_END(BasicZombieWeights);
}
