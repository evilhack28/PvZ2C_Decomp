//
//  S2C_ICloud_DangerRoomLeaderBoard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_ICloud_DangerRoomLeaderBoard);

void S2C_ICloud_DangerRoomLeaderBoard::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_DangerRoom_Public);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_rank, r);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_score, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_name, n);
	REFLECTION_CLASSBUILDER_END(S2C_DangerRoom_Public);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_ICloud_DangerRoomLeaderBoard);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_DangerRoom_Public>, m_dangerRoomLeaderBoard, er);
	REFLECTION_CLASSBUILDER_END(S2C_ICloud_DangerRoomLeaderBoard);
}
