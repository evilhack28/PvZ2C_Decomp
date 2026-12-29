//
//  ZombieDarkKing.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ZombieDarkKing.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieDarkKing);

RT_CLASS_IMPLEMENT(ZombieDarkKingProps);

void ZombieDarkKingProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieDarkKingProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombiePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(HelmType, KnightHelm);
	REFLECTION_CLASSBUILDER_END(ZombieDarkKingProps);
}

void ZombieDarkKing::onEnterState_KingIdle(ZombieState i_state)
{
	GetAnimRig()->PlayStreetIdle();
}
