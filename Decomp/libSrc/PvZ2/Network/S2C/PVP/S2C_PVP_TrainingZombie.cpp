//
//  S2C_PVP_TrainingZombie.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_PVP_TrainingZombie);

void S2C_PVP_TrainingZombie::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_PVP_TrainingZombie);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_Training_ZombieData>, m_trainingList, zi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, m_pvpCoin, ag);
	REFLECTION_CLASSBUILDER_END(S2C_PVP_TrainingZombie);
}
