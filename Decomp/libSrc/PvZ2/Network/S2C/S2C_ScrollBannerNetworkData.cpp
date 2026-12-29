//
//  S2C_ScrollBannerNetworkData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "WorldMap_ScrollBannerButton.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_ScrollBannerNetworkData);

void S2C_ScrollBannerNetworkData::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_ScrollBannerData);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_activityID, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_activityType, ln);
		REFLECTION_CLASSBUILDER_FIELD(bool, op);
	REFLECTION_CLASSBUILDER_END(S2C_ScrollBannerData);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_ScrollBannerNetworkData);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_ScrollBannerData>, BannerList, ai);
	REFLECTION_CLASSBUILDER_END(S2C_ScrollBannerNetworkData);
}
