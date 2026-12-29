//
//  S2C_DangerRoomSkipLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_DangerRoomSkipLevel);

void S2C_DangerRoomSkipLevel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_DangerRoomSkipLevel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlayerInfo, m_playerInfo, p);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_DangerRoomRecord, m_record, ri);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_sunAdd, as);
	REFLECTION_CLASSBUILDER_END(S2C_DangerRoomSkipLevel);
}
