//
//  HeavyShieldAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieFairyTaleGargantuar.h"
#include "ReflectionBuilder.h"

HeavyShieldAnimRig::HeavyShieldAnimRig()
{
	m_queuedDamageStateAnim = -1;
	m_inIntroAnim = 0;
}

RT_CLASS_IMPLEMENT(HeavyShieldAnimRig);

void HeavyShieldAnimRig::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(HeavyShieldAnimRig);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GravestoneAnimRig);

		REFLECTION_CLASSBUILDER_FIELD(int, m_queuedDamageStateAnim);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_inIntroAnim);
	REFLECTION_CLASSBUILDER_END(HeavyShieldAnimRig);
}
