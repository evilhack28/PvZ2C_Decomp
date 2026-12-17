//
//  RiftThemePiggyBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RiftTheme.h"
#include "ReflectionBuilder.h"

RiftThemePiggyBank::RiftThemePiggyBank()
{
	m_productCoin = 0;
}

RT_CLASS_IMPLEMENT(RiftThemePiggyBank);

void RiftThemePiggyBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(RiftThemePiggyBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(RiftTheme);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_productCoin);
	REFLECTION_CLASSBUILDER_END(RiftThemePiggyBank);
}
