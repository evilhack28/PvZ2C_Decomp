//
//  S2C_PlantLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_PlantLevel);

void S2C_PlantLevel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlantLevelInfo);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, plantId, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, level, s);
	REFLECTION_CLASSBUILDER_END(S2C_PlantLevelInfo);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlantLevel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_BonusInfo, m_plantChipInfo, pc);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(S2C_PlantLevelInfo, m_plantLevelInfo, p);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_BonusInfo>, m_materialInfo, i);
	REFLECTION_CLASSBUILDER_END(S2C_PlantLevel);
}
