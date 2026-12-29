//
//  S2C_AvatarLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_AvatarLevel);

void S2C_AvatarLevel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_AvatarLevelInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, avatarId, i);
	REFLECTION_CLASSBUILDER_END(S2C_AvatarLevelInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_AvatarLevel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_BonusInfo, m_avatarChipInfo, dc);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_AvatarLevelInfo, m_avatarLevelInfo, d);
	REFLECTION_CLASSBUILDER_END(S2C_AvatarLevel);
}
