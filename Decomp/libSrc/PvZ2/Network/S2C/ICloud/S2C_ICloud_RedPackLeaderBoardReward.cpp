//
//  S2C_ICloud_RedPackLeaderBoardReward.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_ICloud_RedPackLeaderBoardReward);

void S2C_ICloud_RedPackLeaderBoardReward::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_RedPackContent);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, itemId, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, amount, q);
	REFLECTION_CLASSBUILDER_END(S2C_RedPackContent);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlantPendantInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int64, pendant_id, pi1);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, type_id, pti);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, level, l);
	REFLECTION_CLASSBUILDER_END(S2C_PlantPendantInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_ICloud_RedPackLeaderBoardReward);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_PlantPendantInfo>, m_pendantInfo, pel);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_RedPackContent>, m_prizeInfo, bl);
	REFLECTION_CLASSBUILDER_END(S2C_ICloud_RedPackLeaderBoardReward);
}
