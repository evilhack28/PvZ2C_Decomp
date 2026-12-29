//
//  CollectableSeedPacketPlantable.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableSeedPacket.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableSeedPacketPlantable);

void CollectableSeedPacketPlantable::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CollectableSeedPacketPlantable);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CollectableSeedPacket);

		REFLECTION_CLASSBUILDER_FIELD(int, m_level);
	REFLECTION_CLASSBUILDER_END(CollectableSeedPacketPlantable);
}

bool CollectableSeedPacketPlantable::drawCost()
{
	return false;
}

bool CollectableSeedPacketPlantable::drawSelectionMarker()
{
	return m_packetCursor != NULL;
}
