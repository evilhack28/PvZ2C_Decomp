//
//  NetworkNewerPresent.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "UINewerPresent.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkNewerPresent);

void NetworkNewerPresent::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkPresentContent);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_count, q);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_objectId, i);
	REFLECTION_CLASSBUILDER_END(NetworkPresentContent);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkNewerPresent);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Sexy::RtObject);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::vector<NetworkPresentContent>>, m_contents, gb);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_purchasedPresent, hbg);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, m_orgPrices, org);
	REFLECTION_CLASSBUILDER_END(NetworkNewerPresent);
}
