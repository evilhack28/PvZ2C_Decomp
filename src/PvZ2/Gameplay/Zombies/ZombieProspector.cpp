//
//  ZombieProspector.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePropertySheet.h"
#include "ZombieProspector.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieProspector);

void ZombieProspector::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieProspector);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(float, m_deferredDamage);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_countdown);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_lastParticlePosition);
	REFLECTION_CLASSBUILDER_END(ZombieProspector);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(Blastoff, ZS_Prospector_Blastoff);
		STATEMACHINE_BUILDER_ADDSTATE(Flying, ZS_Prospector_Flying);
		STATEMACHINE_BUILDER_ADDSTATE(Landing, ZS_Prospector_Landing);
		STATEMACHINE_BUILDER_ADDSTATE(Stunned, ZS_Prospector_Stunned);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieProspectorProps);

void ZombieProspectorProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieProspectorProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

	REFLECTION_CLASSBUILDER_END(ZombieProspectorProps);
}
