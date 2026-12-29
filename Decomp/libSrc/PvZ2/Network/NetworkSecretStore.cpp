//
//  NetworkSecretStore.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "UISecretStore.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkSecretStore);

void NetworkSecretStore::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(SecretStoreContent);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_count, q);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_objectId, i);
	REFLECTION_CLASSBUILDER_END(SecretStoreContent);

	REFLECTION_CLASSBUILDER_BEGIN(SecretStoreBundle);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_leftBuyCount, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_price, c);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_objectId, oi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<SecretStoreContent>, m_contents, b);
	REFLECTION_CLASSBUILDER_END(SecretStoreBundle);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkSecretStore);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Sexy::RtObject);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<SecretStoreBundle>, m_bundles, si);
	REFLECTION_CLASSBUILDER_END(NetworkSecretStore);
}
