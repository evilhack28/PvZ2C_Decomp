//
//  NoviceSevenDaysTaskPassLevelWithCheckListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "LawnApp.h"
#include "WorldMap.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "UISelectHardLevelMode.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(NoviceSevenDaysTaskPassLevelWithCheckListener);

/////////////// Listener ///////////////

void NoviceSevenDaysTaskPassLevelWithCheckListener::onLevelEnded(LevelDefinitionForTask* i_defTask)
{
	NoviceSevenDaysTaskWorldLevelData* data = nullptr;
	if (GeneralTaskPtr->TaskConfig)
		data = GeneralTaskPtr->TaskConfig->Cast<NoviceSevenDaysTaskWorldLevelData>();
	if (data && (!data->NeedWin || i_defTask->isWin) && i_defTask->isHard == data->IsHardLevel && data->IsBossLevel == i_defTask->isBoss && std::find(data->WorldNameList.begin(), data->WorldNameList.end(), i_defTask->levelName) != data->WorldNameList.end() && (data->Level == 0 || data->Level == i_defTask->levelNumber))
		CounterAdd();
}

void NoviceSevenDaysTaskPassLevelWithCheckListener::OnWorldMapWorldLoaded()
{
	if (m_centerOnEvent.empty())
		return;
	gLawnApp->GetWorldMap()->CenterOnMapEvent(m_centerOnEvent, false);
	if (ProfileMgr::GetInstance().GetCurrentProfile()->GetLevelCompleted(m_theLevel))
		UISelectHardLevelModeWidget::create(gLawnApp->GetWorldMap(), m_theLevel);
	m_centerOnEvent = "";
	m_theLevel = "";
}

/////////////// Reflection ///////////////

void NoviceSevenDaysTaskPassLevelWithCheckListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NoviceSevenDaysTaskPassLevelWithCheckListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(NoviceSevenDaysTaskPassLevelWithCheckListener);
}
