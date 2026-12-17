//
//  ArtifactDragon.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactDragon::~ArtifactDragon()
{
}

RT_CLASS_IMPLEMENT(ArtifactDragon);

void ArtifactDragon::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactDragon);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(int, m_mainDragonLength);
	REFLECTION_CLASSBUILDER_END(ArtifactDragon);
}
