//
//  CollectableWeapon.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableWeapon.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableWeapon);

RT_CLASS_IMPLEMENT(CollectableWeaponType);

void CollectableWeaponType::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableWeaponType);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CollectableType);

	REFLECTION_CLASSBUILDER_END(CollectableWeaponType);
}

std::string CollectableWeapon::GetSeedName()
{
	return m_seedName;
}

void CollectableWeapon::onDestroy()
{
	if (m_seedPacketImage)
	{
		delete m_seedPacketImage;
		m_seedPacketImage = NULL;
	}
}
