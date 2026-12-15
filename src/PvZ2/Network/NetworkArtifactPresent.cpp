//
//  NetworkArtifactPresent.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "UIArtifactPresent.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkArtifactPresent);

void NetworkArtifactPresent::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkArtifactPresentContent);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_count, q);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_objectId, i);
	REFLECTION_CLASSBUILDER_END(NetworkArtifactPresentContent);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkArtifactPresent);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Sexy::RtObject);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::vector<NetworkArtifactPresentContent>>, m_contents, gb);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_purchasedPresent, hbg);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_orgPrices, org);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_isInStock, gb_open_status);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<int>, lineUp);
	REFLECTION_CLASSBUILDER_END(NetworkArtifactPresent);
}
