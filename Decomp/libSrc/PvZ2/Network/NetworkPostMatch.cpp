//
//  NetworkPostMatch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "JoustNetworkMgr.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkPostMatch);

void NetworkPostMatch::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkPostMatch);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::wstring, OpponentName, n);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, OpponentAvatarId, fi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, OpponentScore, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, ReplayData, r);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, ArtifactOrderId, on);
	REFLECTION_CLASSBUILDER_END(NetworkPostMatch);
}
