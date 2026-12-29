//
//  DinosaurAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Dinosaur.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(DinosaurAnimRig);

void DinosaurAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(DinosaurAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CreatureAnimRig);

	REFLECTION_CLASSBUILDER_END(DinosaurAnimRig);
}
