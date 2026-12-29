//
//  ArtifactWeatherMonkeyProjectileSmall.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Artifact.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ArtifactWeatherMonkeyProjectileSmall);

void ArtifactWeatherMonkeyProjectileSmall::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ArtifactWeatherMonkeyProjectileSmall);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Projectile);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<BoardEntity>, m_overrideTarget);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_bezierPos);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_originalPos);
		REFLECTION_CLASSBUILDER_FIELD(int, m_index);
	REFLECTION_CLASSBUILDER_END(ArtifactWeatherMonkeyProjectileSmall);
}
