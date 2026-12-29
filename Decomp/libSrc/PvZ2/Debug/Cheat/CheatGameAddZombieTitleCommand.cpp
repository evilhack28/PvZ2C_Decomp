//
//  CheatGameAddZombieTitleCommand.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-14.
//

#include "SexyAppFramework/Common.h"

#include "PVZCheats.h"
#include "EntityFinder.h"
#include "Zombie.h"

/////////////// Cheats ///////////////

void CheatGameAddZombieTitleCommand::CheatAddZombieTitles()
{
	std::vector<BoardEntity*> entityList;
	EntityFinder::GetEntitiesOnBoard(entityList, ENTITYTYPE_ZOMBIE);

	for (size_t i = 0; i < entityList.size(); i++)
	{
		Zombie* zombie = entityList[i]->Cast<Zombie>();
		if (zombie)
		{
			zombie->CheatAddZombieTitles(m_titleId);
		}
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(CheatGameAddZombieTitleCommand);
