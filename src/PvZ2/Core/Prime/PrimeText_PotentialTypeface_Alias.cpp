//
//  PrimeText_PotentialTypeface_Alias.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "PrimeText_PotentialTypeface.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PrimeText_PotentialTypeface_Alias);

void PrimeText_PotentialTypeface_Alias::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PrimeText_PotentialTypeface_Alias);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ObjectTypeDescriptor);

		REFLECTION_CLASSBUILDER_FIELD(std::string, Font);
	REFLECTION_CLASSBUILDER_END(PrimeText_PotentialTypeface_Alias);
}
