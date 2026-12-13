//
//  C2S_PVP_SellZombies.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(C2S_PVP_SellZombies);

void C2S_PVP_SellZombies::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(C2S_PVP_ZombieNum);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_serverID, id);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_num, num);
	REFLECTION_CLASSBUILDER_END(C2S_PVP_ZombieNum);

	REFLECTION_CLASSBUILDER_BEGIN(C2S_PVP_SellZombies);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<C2S_PVP_ZombieNum>, m_sellList, zi);
	REFLECTION_CLASSBUILDER_END(C2S_PVP_SellZombies);
}
