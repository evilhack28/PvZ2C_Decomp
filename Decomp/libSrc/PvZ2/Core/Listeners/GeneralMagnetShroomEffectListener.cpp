//
//  GeneralMagnetShroomEffectListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "Plant.h"
#include "Zombie.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "GameEventMgr.h"
#include "PVZ1ModeUtils.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralMagnetShroomEffectListener);

/////////////// Listener ///////////////

void GeneralMagnetShroomEffectListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::MagnetShroomPullHelm, Sexy::MakeDelegate(*this, &GeneralMagnetShroomEffectListener::onMagnetShroomPullHelm));
	NeedRemoveListener = true;
}

void GeneralMagnetShroomEffectListener::onMagnetShroomPullHelm(Plant* i_plant, BoardEntity* i_boardEntity)
{
	if (GeneralTaskPtr->TaskConfig && GeneralTaskPtr->TaskConfig->Cast<PvZ1AchievementData>() && PVZ1ModeUtils::IsPlayingPVZ1Level())
		CounterAdd();
}

/////////////// Reflection ///////////////

void GeneralMagnetShroomEffectListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralMagnetShroomEffectListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralMagnetShroomEffectListener);
}
