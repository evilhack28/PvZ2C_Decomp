//
//  NetworkGetMysteryStore.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "MysteryCrystal.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkGetMysteryStore);

void NetworkGetMysteryStore::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StoreData);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_objectId, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_price, c);
	REFLECTION_CLASSBUILDER_END(StoreData);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkGetMysteryStore);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::vector<StoreData>>, StoreInfos, si);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<int>, PurchasedInfos, bp);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, GainedMaterials, wl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, GainedLimit, l);
	REFLECTION_CLASSBUILDER_END(NetworkGetMysteryStore);
}
