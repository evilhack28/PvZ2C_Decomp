//
//  ArtifactSquid.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactSquid::~ArtifactSquid()
{
}

RT_CLASS_IMPLEMENT(ArtifactSquid);

void ArtifactSquid::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactSquid);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(int, m_passivePickNum);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_passiveLaunchStartTime);
	REFLECTION_CLASSBUILDER_END(ArtifactSquid);
}
