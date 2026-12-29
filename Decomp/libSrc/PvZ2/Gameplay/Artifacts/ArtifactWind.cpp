//
//  ArtifactWind.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "HeianWindSystem.h"
#include "ReflectionBuilder.h"

ArtifactWind::~ArtifactWind()
{
}

RT_CLASS_IMPLEMENT(ArtifactWind);

void ArtifactWind::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactWind);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_state);
	REFLECTION_CLASSBUILDER_END(ArtifactWind);
}
