//
//  ZombieDinoStealEgg.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDinoStealEgg.h"

#include "ReflectionBuilder.h"
#include "StateMachineTableBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDinoStealEgg);

void ZombieDinoStealEgg::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDinoStealEgg);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Zombie);

		REFLECTION_CLASSBUILDER_FIELD(std::string, m_carriedEgg);
		REFLECTION_CLASSBUILDER_FIELD(int, m_TargetGridX);
	REFLECTION_CLASSBUILDER_END(ZombieDinoStealEgg);

	STATEMACHINE_BUILDER_BEGIN(ZombieState);
		STATEMACHINE_BUILDER_ADDSTATE(ThrowEgg, ZDBS_ThrowEgg);
		STATEMACHINE_BUILDER_ADDSTATE(FallGetUp, ZDBS_FallGetUp);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDinoStealEggProps);

void ZombieDinoStealEggProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDinoStealEggProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<EntityWeight>, EggTypesToSpawn);
		REFLECTION_CLASSBUILDER_FIELD(int, ThrowEggGridX);
	REFLECTION_CLASSBUILDER_END(ZombieDinoStealEggProps);
}

#include "Zombie.h"
void ZombieDinoStealEgg::onDestroy()
{
	 Zombie::onDestroy();
}
