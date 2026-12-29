//
//  S2C_TimeLevelNodeList.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_TimeLevelNodeList);

void S2C_TimeLevelNodeList::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_TimeLevelNodeContent);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, iLevelId, ci);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(uint32, iTime, lut);
	REFLECTION_CLASSBUILDER_END(S2C_TimeLevelNodeContent);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_TimeLevelNodeList);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_iLevelID, ci);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_TimeLevelNodeContent>, m_vCDingNodeList, cl);
	REFLECTION_CLASSBUILDER_END(S2C_TimeLevelNodeList);
}
