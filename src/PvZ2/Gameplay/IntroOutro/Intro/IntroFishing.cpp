//
//  IntroFishing.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "IntroFishing.h"
#include "StateMachineTableBuilder.h"

IntroFishingProperties::IntroFishingProperties()
{
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(IntroFishing);

void IntroFishing::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(IntroFishing);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(StandardLevelIntro);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Effect_BouncingArrow>, m_arrowEffect);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<RtWeakPtr<Zombie>>, m_zombies);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_canTouch);
	REFLECTION_CLASSBUILDER_END(IntroFishing);

	STATEMACHINE_BUILDER_BEGIN(FIState);
		STATEMACHINE_BUILDER_ADDSTATE(StartTutorial, FIState_StartTutorial);
		STATEMACHINE_BUILDER_ADDSTATE(ChangeLaser, FIState_ChangeLaser);
		STATEMACHINE_BUILDER_ADDSTATE(CannonDesc, FIState_CannonDesc);
		STATEMACHINE_BUILDER_ADDSTATE(StartGame, FIState_StartGame);
	STATEMACHINE_BUILDER_END();
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(IntroFishingProperties);

void IntroFishingProperties::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(IntroFishingProperties);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(StandardLevelIntroProperties);

	REFLECTION_CLASSBUILDER_END(IntroFishingProperties);
}

#include "StandardLevelIntro.h"
void IntroFishing::initializeModule()
{
	 StandardLevelIntro::initializeModule();
}

void IntroFishing::onGameplayStarted()
{
}
