//
//  NetworkWebCallScoreStoreBuy.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "WebViewInteractMgr.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkWebCallScoreStoreBuy);

void NetworkWebCallScoreStoreBuy::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkWebCallScoreStoreBuy);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, Id, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, ConsumeScore, s);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, PreviousScore, ts);
	REFLECTION_CLASSBUILDER_END(NetworkWebCallScoreStoreBuy);
}
