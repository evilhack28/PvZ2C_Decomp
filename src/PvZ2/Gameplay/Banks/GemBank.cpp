//
//  GemBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "GemBank.h"

void GemBank::initLoadingResourcesGroupList()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GemBank);

void GemBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GemBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(GemBank);
}

void GemBank::onGemCurrencyBanked(int iAdd)
{
	m_gemCurrency += iAdd;
	calcSpinTime();
}
