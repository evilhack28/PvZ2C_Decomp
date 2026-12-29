//
//  CollectableSeedPacket.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableSeedPacket.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableSeedPacket);

RT_CLASS_IMPLEMENT(CollectableSeedPacketType);

void CollectableSeedPacketType::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableSeedPacketType);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CollectableType);

	REFLECTION_CLASSBUILDER_END(CollectableSeedPacketType);
}

bool CollectableSeedPacket::drawSelectionMarker()
{
	return false;
}

bool CollectableSeedPacket::drawCost()
{
	return true;
}
