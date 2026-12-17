//
//  SteamManholeChallenge.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "RiftChallenges.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(SteamManholeChallenge);

void SteamManholeChallenge::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(SteamManholeChallenge);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Challenge);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_manholeEntered);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<class UIWidget>, m_plantCountUI);
	REFLECTION_CLASSBUILDER_END(SteamManholeChallenge);
}
