//
//  ActionRebateReward.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-13.
//

#include "SexyAppFramework/Common.h"

#include "WorldMapActions.h"
#include "LawnApp.h"
#include "GameEventMgr.h"
#include "RtDelegate.h"
#include "PlayerInfo.h"
#include "ProfileMgr.h"
#include "gameNetWork/NetworkData.h"

/////////////// Lifecycle ///////////////

void ActionRebateReward::Start()
{
	if (gLawnApp->GetRealBeijingTime() > 0)
	{
		AddMessage();
		AndroidRequestProcess();
	}
	else
		onActionRebateRewardClosed();
}

void ActionRebateReward::onActionRebateRewardClosed()
{
	m_isFinished = true;
	gMessageRouter->Unsubscribe(this);
}

/////////////// Logic ///////////////

void ActionRebateReward::AddMessage()
{
	gMessageRouter->Subscribe(Message::GotChristmasCheckRebate, Sexy::MakeDelegate(*this, &ActionRebateReward::GotCheckRebateData));
}

void ActionRebateReward::AndroidRequestProcess()
{
	S2C_ChristmasCheckRebate data;
	PlayerInfo* playerInfo = ProfileMgr::GetInstance().GetCurrentProfile();
	std::vector<int> state = playerInfo->GetRebateRewardState();
	int needCharge[3] = { 10, 30, 60 };
	int charge = playerInfo->GetRebateCharge();
	for (int i = 0; i < 3; i++)
	{
		if (state[i] == 0 && charge >= needCharge[i])
			state[i] = 1;
	}
	playerInfo->SetRebateRewardState(state);
	data.m_vStateFlag = playerInfo->GetRebateRewardState();
	GotCheckRebateData(&data);
}

void ActionRebateReward::GotCheckRebateData(S2C_ChristmasCheckRebate* pData)
{
	if (pData && pData->CanGetReward())
		gLawnApp->ShowNewerPresentUI(1012);
	else
		onActionRebateRewardClosed();
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ActionRebateReward);
