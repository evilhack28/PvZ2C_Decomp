//
//  S2C_GachaDetailMsg.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "UIGachaDetail.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_GachaDetailMsg);

void S2C_GachaDetailMsg::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlayerGetGachaInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_plantGroup, pl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_pieceGroup, pcl);
	REFLECTION_CLASSBUILDER_END(S2C_PlayerGetGachaInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlayerGetAvatarInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_plantGroup, dl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_pieceGroup, dcl);
	REFLECTION_CLASSBUILDER_END(S2C_PlayerGetAvatarInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlayerGetGachaGroupInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlayerGetGachaInfo, m_chest1, 1);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlayerGetGachaInfo, m_chest2, 2);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlayerGetGachaInfo, m_chest3, 3);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlayerGetAvatarInfo, m_chest4, 4);
	REFLECTION_CLASSBUILDER_END(S2C_PlayerGetGachaGroupInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_GachaDetailMsg);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD(std::string, v);
		REFLECTION_CLASSBUILDER_FIELD(S2C_PlayerGetGachaGroupInfo, gpl);
		REFLECTION_CLASSBUILDER_FIELD(S2C_PlayerGetGachaGroupInfo, ti);
	REFLECTION_CLASSBUILDER_END(S2C_GachaDetailMsg);
}
