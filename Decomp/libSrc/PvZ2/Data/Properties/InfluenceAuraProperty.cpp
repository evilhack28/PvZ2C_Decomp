//
//  InfluenceAuraProperty.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "CardInfluence.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT_ABSTRACT(InfluenceAuraProperty);

void InfluenceAuraProperty::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(InfluenceAuraProperty);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Sexy::RtObject);

	REFLECTION_CLASSBUILDER_END(InfluenceAuraProperty);
}
