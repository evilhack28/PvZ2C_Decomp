//
//  ArtifactBlackhole.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactBlackhole::~ArtifactBlackhole()
{
}

RT_CLASS_IMPLEMENT(ArtifactBlackhole);

void ArtifactBlackhole::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactBlackhole);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

	REFLECTION_CLASSBUILDER_END(ArtifactBlackhole);
}

void ArtifactBlackhole::AutoClick(int i_arg)
{
}
