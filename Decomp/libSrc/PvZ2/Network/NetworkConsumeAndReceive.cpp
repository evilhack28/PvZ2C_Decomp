//
//  NetworkConsumeAndReceive.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "FestivalEventUI.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkConsumeAndReceive);

void NetworkConsumeAndReceive::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ConsumeAndReceiveReward);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, PlantId, i);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, Amount, q);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, Gems, g);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, Received, s);
	REFLECTION_CLASSBUILDER_END(ConsumeAndReceiveReward);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkConsumeAndReceive);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, BannerId, pi);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<ConsumeAndReceiveReward>, List, bl);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int32, Number, n);
	REFLECTION_CLASSBUILDER_END(NetworkConsumeAndReceive);
}
