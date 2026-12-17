//
//  CollectableArenaZombie.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "CollectableArenaZombie.h"
#include "Collectable.h"
#include "ReflectionBuilder.h"

bool CollectableArenaZombie::drawCost()
{
	return false;
}

RT_CLASS_IMPLEMENT(CollectableArenaZombie);

bool CollectableArenaZombie::onTouchEvent(const Sexy::Touch& i_arg)
{
	return false;
}

void CollectableArenaZombie::registerForEvents()
{
	Collectable::registerForEvents();
}

void CollectableArenaZombie::onDestroy()
{
	if (m_seedPacketImage)
	{
		delete m_seedPacketImage;
		m_seedPacketImage = NULL;
	}
}
