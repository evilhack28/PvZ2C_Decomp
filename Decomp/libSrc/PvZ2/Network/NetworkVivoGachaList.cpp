//
//  NetworkVivoGachaList.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "WorldMap_VivoGameCenterButton.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkVivoGachaList);

void NetworkVivoGachaList::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NetworkVivoGachaList);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);
	REFLECTION_CLASSBUILDER_END(NetworkVivoGachaList);
}
