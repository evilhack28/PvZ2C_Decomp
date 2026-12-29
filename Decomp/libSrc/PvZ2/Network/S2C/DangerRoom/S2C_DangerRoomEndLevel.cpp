//
//  S2C_DangerRoomEndLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_DangerRoomEndLevel);

void S2C_DangerRoomEndLevel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_DangerRoomEndLevel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_score, sc);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_rewardMedal, am);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_sunAdd, as);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_isCheatingCheckWarningLevel, ct);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_DangerRoomRecord, m_record, ri);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_DangerRoomPlantNum>, m_plantsAdd, apnl);
	REFLECTION_CLASSBUILDER_END(S2C_DangerRoomEndLevel);
}
