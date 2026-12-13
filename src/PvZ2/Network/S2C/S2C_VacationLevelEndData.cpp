//
//  S2C_VacationLevelEndData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

S2C_VacationLevelEndData::S2C_VacationLevelEndData()
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_VacationLevelEndData);

void S2C_VacationLevelEndData::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_VacationLevelEndData);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(VacationMaterialItem, m_drop, b);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<VacationMaterialItem>, m_total, il);
	REFLECTION_CLASSBUILDER_END(S2C_VacationLevelEndData);
}
