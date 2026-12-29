//
//  S2C_DeleteTimeLevel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_DeleteTimeLevel);

void S2C_DeleteTimeLevel::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_DeleteTimeLevel);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_iLevelID, ci);
	REFLECTION_CLASSBUILDER_END(S2C_DeleteTimeLevel);
}
