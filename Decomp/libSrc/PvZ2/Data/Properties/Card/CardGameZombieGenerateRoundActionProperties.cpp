//
//  CardGameZombieGenerateRoundActionProperties.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "CardGameRound.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT_ABSTRACT(CardGameZombieGenerateRoundActionProperties);

void CardGameZombieGenerateRoundActionProperties::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CardGameZombieGenerateRoundActionProperties);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CardGameRoundActionProperties);

		REFLECTION_CLASSBUILDER_FIELD(std::vector<CardGameZombieGenerateData>, ZombieList);
	REFLECTION_CLASSBUILDER_END(CardGameZombieGenerateRoundActionProperties);
}
