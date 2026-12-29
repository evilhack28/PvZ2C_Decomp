//
//  ArtifactMagicBeans.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactMagicBeans::~ArtifactMagicBeans()
{
}

RT_CLASS_IMPLEMENT(ArtifactMagicBeans);

void ArtifactMagicBeans::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactMagicBeans);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

	REFLECTION_CLASSBUILDER_END(ArtifactMagicBeans);
}

void ArtifactMagicBeans::Update()
{
	Artifact::Update();
}
