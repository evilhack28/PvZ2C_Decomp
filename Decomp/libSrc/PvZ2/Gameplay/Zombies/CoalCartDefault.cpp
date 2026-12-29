//
//  CoalCartDefault.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Armor.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CoalCartDefault);

void CoalCartDefault::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CoalCartDefault);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Armor);

		REFLECTION_CLASSBUILDER_FIELD(float, m_FireDamage);
	REFLECTION_CLASSBUILDER_END(CoalCartDefault);
}
