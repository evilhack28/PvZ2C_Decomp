//
//  GridItemCardGameZombieAction.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "GridItemCardGameZombie.h"

GridItemCardGameZombieAction::~GridItemCardGameZombieAction()
{
}

bool GridItemCardGameZombieAction::IsIntention()
{
	return m_intentionCountDown > 1;
}
