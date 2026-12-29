//
//  S2C_RedPackMsg.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "UIRedPacket.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(S2C_RedPackMsg);

void S2C_RedPackMsg::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(S2C_PlayerGetRedPacket);
		REFLECTION_CLASSBUILDER_FIELD(std::string, n);
		REFLECTION_CLASSBUILDER_FIELD(std::string, t);
		REFLECTION_CLASSBUILDER_FIELD(int32, i);
		REFLECTION_CLASSBUILDER_FIELD(int32, q);
	REFLECTION_CLASSBUILDER_END(S2C_PlayerGetRedPacket);

	REFLECTION_CLASSBUILDER_BEGIN(S2C_RedPackMsg);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD(int32, l);
		REFLECTION_CLASSBUILDER_FIELD(int32, s);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<S2C_PlayerGetRedPacket>, m);
	REFLECTION_CLASSBUILDER_END(S2C_RedPackMsg);
}
