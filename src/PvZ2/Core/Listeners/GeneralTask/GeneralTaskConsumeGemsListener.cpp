//
//  GeneralTaskConsumeGemsListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-05.
//

#include "SexyAppFramework/Common.h"

#include "TravelLogListener.h"
#include "GeneralTask.h"
#include "GeneralTaskConfig.h"
#include "ActivityManager.h"
#include "LawnApp.h"
#include "PlayerInfo.h"
#include "ProfileMgr.h"
#include "StringHelper.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

static time_t ToLocalTimeStamp(time_t i_time)
{
	return i_time;
}

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskConsumeGemsListener);

/////////////// Listener ///////////////

void GeneralTaskConsumeGemsListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::RefreshSomeTasksData, Sexy::MakeDelegate(*this, &GeneralTaskConsumeGemsListener::onRefreshTaskInfo));
	NeedRemoveListener = true;
	onRefreshTaskInfo();
}

void GeneralTaskConsumeGemsListener::onRefreshTaskInfo()
{
	PlayerInfo* profile = ProfileMgr::GetInstance().GetCurrentProfile();
	time_t realTime = gLawnApp->GetRealBeijingTime();
	time_t t = ToLocalTimeStamp(realTime ? realTime : Sexy::SexyTime() / 1000);
	struct tm* now = gLawnApp->BeijingTime(&t);
	int today = (now->tm_year + 1900) * 10000 + (now->tm_mon + 1) * 100 + now->tm_mday;
	BattleOrderTaskData* battleOrder = NULL;
	if (GeneralTaskPtr->TaskConfig)
		battleOrder = GeneralTaskPtr->TaskConfig->Cast<BattleOrderTaskData>();
	GiftFoReturnTaskData* giftFoReturn = NULL;
	if (GeneralTaskPtr->TaskConfig)
		giftFoReturn = GeneralTaskPtr->TaskConfig->Cast<GiftFoReturnTaskData>();
	NFSLinkageGradeTaskData* nfsLinkage = NULL;
	if (GeneralTaskPtr->TaskConfig)
		nfsLinkage = GeneralTaskPtr->TaskConfig->Cast<NFSLinkageGradeTaskData>();
	int activityId = Activity_BattleOrder;
	if (!battleOrder)
	{
		activityId = Activity_GiftFoReturn;
		if (!giftFoReturn)
		{
			activityId = 0;
			if (nfsLinkage)
				activityId = 10882;
		}
	}
	ActiveItem item = gActivityManager->GetActiveItem(activityId);
	int gems = 0;
	if (item.IsValid() && item.m_bOpen)
		gems = profile->GetNumGemConsumeRecordedBetween(StringHelper::ToInt(item.m_strStartDate), today);
	Sexy::OutputDebugStrF("Gem Consume Currency, date is %d, gems are %d", today, gems);
	GeneralTaskPtr->TaskProgress = gems;
	if (GeneralTaskPtr->TaskConfig->Counter <= gems && GeneralTaskPtr->CurrentState != 3)
	{
		GeneralTaskPtr->CurrentState = 2;
		RemoveListener();
	}
	GeneralTaskPtr->SaveTask();
}

/////////////// Reflection ///////////////

void GeneralTaskConsumeGemsListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskConsumeGemsListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskConsumeGemsListener);

}
