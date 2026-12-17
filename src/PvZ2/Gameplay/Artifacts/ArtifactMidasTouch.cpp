//
//  ArtifactMidasTouch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactMidasTouch::ArtifactMidasTouch()
{
	m_nextSkill = PVZ_EOT();
}

RT_CLASS_IMPLEMENT(ArtifactMidasTouch);

void ArtifactMidasTouch::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactMidasTouch);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(float, m_nextSkill);
	REFLECTION_CLASSBUILDER_END(ArtifactMidasTouch);
}
