//
//  ArtifactArcade.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactArcade::~ArtifactArcade()
{
}

RT_CLASS_IMPLEMENT(ArtifactArcade);

void ArtifactArcade::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactArcade);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

	REFLECTION_CLASSBUILDER_END(ArtifactArcade);
}

void ArtifactArcade::Update()
{
	Artifact::Update();
}
