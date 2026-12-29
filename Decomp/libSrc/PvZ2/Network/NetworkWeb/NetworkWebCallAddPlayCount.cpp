//
//  NetworkWebCallAddPlayCount.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "WebViewInteractMgr.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkWebCallAddPlayCount);

void NetworkWebCallAddPlayCount::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkWebCallAddPlayCount);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, PlayCount, i);
	REFLECTION_CLASSBUILDER_END(NetworkWebCallAddPlayCount);
}
