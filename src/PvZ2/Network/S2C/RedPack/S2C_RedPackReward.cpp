//
//  S2C_RedPackReward.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "UIRedPacket.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_RedPackReward);

void S2C_RedPackReward::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_RedPackSth);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, itemId, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, amount, q);
	REFLECTION_CLASSBUILDER_END(S2C_RedPackSth);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_RedPackReward);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_bigRedpackCount, l);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_smallRedpackCount, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int32>, m_coinInfos, c);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_RedPackSth>, m_prizeInfos, r);
	REFLECTION_CLASSBUILDER_END(S2C_RedPackReward);
}
