//
//  ComponentOnDeath_SpawnZombie.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ComponentOnDeath.h"
#include "ReflectionBuilder.h"

ComponentOnDeath_SpawnZombie::ComponentOnDeath_SpawnZombie()
{
	m_zombieRiseFromGround = 0;
	m_zombieLevel = 1;
}

RT_CLASS_IMPLEMENT(ComponentOnDeath_SpawnZombie);

void ComponentOnDeath_SpawnZombie::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ComponentOnDeath_SpawnZombie);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ComponentOnDeath);

		REFLECTION_CLASSBUILDER_FIELD(std::string, m_zombieTypeToSpawn);
		REFLECTION_CLASSBUILDER_FIELD(int, m_zombieLevel);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_zombieRiseFromGround);
	REFLECTION_CLASSBUILDER_END(ComponentOnDeath_SpawnZombie);
}
