//
//  ArtifactWeatherMonkey.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

ArtifactWeatherMonkey::~ArtifactWeatherMonkey()
{
}

RT_CLASS_IMPLEMENT(ArtifactWeatherMonkey);

void ArtifactWeatherMonkey::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactWeatherMonkey);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Artifact);

		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_nextMissileTime);
	REFLECTION_CLASSBUILDER_END(ArtifactWeatherMonkey);
}
