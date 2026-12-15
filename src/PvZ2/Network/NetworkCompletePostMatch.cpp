//
//  NetworkCompletePostMatch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "JoustNetworkMgr.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkCompletePostMatch);

void NetworkCompletePostMatch::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkCompletePostMatch);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, WinStreakNum, wn);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<JoustBonusInfo>, Rewards, a);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, EarnedCrown, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, CheatingCheckWarningLevel, ct);
	REFLECTION_CLASSBUILDER_END(NetworkCompletePostMatch);
}
