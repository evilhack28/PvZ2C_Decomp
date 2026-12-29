//
//  S2C_BossChallengeLevelEndData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

S2C_BossChallengeLevelEndData::S2C_BossChallengeLevelEndData()
{
	m_score = 0;
	m_medal = 0;
	m_medalID = 0;
	m_medalAdd = 0;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_BossChallengeLevelEndData);

void S2C_BossChallengeLevelEndData::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_BossChallengeLevelEndData);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_score, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_medal, mn);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_medalID, mi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_medalAdd, amn);
	REFLECTION_CLASSBUILDER_END(S2C_BossChallengeLevelEndData);
}
