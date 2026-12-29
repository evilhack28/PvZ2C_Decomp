//
//  NetworkEndOfPlay.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "RiftNetworkMgr.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkEndOfPlay);

void NetworkEndOfPlay::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkEndOfPlay);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, CurrentZPS, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<RiftPerkData>, DrawPerks, gl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<RiftBonusInfo>, Rewards, bl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<RiftBonusInfo>, BonusRewards, cbl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<RiftBonusInfo>, FirstClearRewards, fb);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, CurrentTotalScore, ts);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, CheatingCheckWarningLevel, ct);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, ConsumeDuel, cd);
	REFLECTION_CLASSBUILDER_END(NetworkEndOfPlay);
}
