//
//  NewspaperArmor.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Armor.h"
#include "ReflectionBuilder.h"

NewspaperArmor::NewspaperArmor()
{
	m_onFire = 0;
}

RT_CLASS_IMPLEMENT(NewspaperArmor);

void NewspaperArmor::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewspaperArmor);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Armor);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_onFire);
	REFLECTION_CLASSBUILDER_END(NewspaperArmor);
}
