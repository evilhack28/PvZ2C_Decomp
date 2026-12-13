//
//  S2C_ICloud_RedPackLeaderBoard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_ICloud_RedPackLeaderBoard);

void S2C_ICloud_RedPackLeaderBoard::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_RedPack_Public);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_rank, r);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_score, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_name, n);
	REFLECTION_CLASSBUILDER_END(S2C_RedPack_Public);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_ICloud_RedPackLeaderBoard);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_RedPack_Public>, m_redPackLeaderBoard, ny5rpprl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_selfInRank, sir);
	REFLECTION_CLASSBUILDER_END(S2C_ICloud_RedPackLeaderBoard);
}
