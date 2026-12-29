//
//  ZombiePVPShadowImp.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPImp.h"

ZombiePVPShadowImpProps::~ZombiePVPShadowImpProps()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPShadowImpProps);

void ZombiePVPShadowImpProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPShadowImpProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_FIELD(pvztime_t, ShadowTime);

	REFLECTION_CLASSBUILDER_END(ZombiePVPShadowImpProps);
}

void ZombiePVPShadowImp::ApplyZombieFood()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombiePVPShadowImp);

void ZombiePVPShadowImp::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombiePVPShadowImp);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePVPImp);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_iDestoryTime);
	REFLECTION_CLASSBUILDER_END(ZombiePVPShadowImp);
}

ZombiePVPShadowImp::ZombiePVPShadowImp()
{
	m_iDestoryTime = PVZ_EOT();
}

void ZombiePVPShadowImp::onUpdate()
{
	ZombiePVPImp::onUpdate();
	if (PVZ_T() > m_iDestoryTime)
		Destroy();
}
