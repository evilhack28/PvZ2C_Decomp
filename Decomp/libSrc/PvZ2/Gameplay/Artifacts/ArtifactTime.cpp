//
//  ArtifactTime.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactTime::~ArtifactTime()
{
}

RT_CLASS_IMPLEMENT(ArtifactTime);

void ArtifactTime::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactTime);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<RtWeakPtr<Zombie> >, m_warpingZombies);
	REFLECTION_CLASSBUILDER_END(ArtifactTime);
}

void ArtifactTime::Update()
{
	Artifact::Update();
}
