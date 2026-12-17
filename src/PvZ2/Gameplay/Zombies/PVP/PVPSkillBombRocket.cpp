//
//  PVPSkillBombRocket.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombiePVPSkill_Bomb.h"
#include "ReflectionBuilder.h"

PVPSkillBombRocket::PVPSkillBombRocket()
{
}

RT_CLASS_IMPLEMENT(PVPSkillBombRocket);

void PVPSkillBombRocket::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PVPSkillBombRocket);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CannonRocket);

	REFLECTION_CLASSBUILDER_END(PVPSkillBombRocket);
}
