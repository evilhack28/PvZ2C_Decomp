//
//  CServerTimeHandler_SingleGacha.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LawnApp.h"
#include "MetricsCollector.h"
#include "ProfileUtils.h"
#include "PlayerInfo.h"
#include "PVZ2UIPlantCard.h"
#include "ServerTimeHandler.h"

/////////////// Lifecycle ///////////////

CServerTimeHandler_SingleGacha::CServerTimeHandler_SingleGacha()
{
}

CServerTimeHandler_SingleGacha::~CServerTimeHandler_SingleGacha()
{
}

/////////////// Server time ///////////////

void CServerTimeHandler_SingleGacha::OnServerTimeGet(bool bRet, long serverTime)
{
	PlayerInfo* playerInfo = ProfileUtils::Profile();
	if (playerInfo)
	{
		bool canFree = playerInfo->canFreeGacha();
		EventMetrics* metrics;
		if (canFree)
		{
			playerInfo->setLastFreeGachaTime(gLawnApp->GetRealBeijingTime());
			metrics = new EventMetrics("gacha_free", 1, 0);
			Sexy::OutputDebugStrF("ghzhou StorePanelUI gacha Dimand once free");
		}
		else
		{
			metrics = new EventMetrics("gacha_diamond", 1, gLawnApp->m_gachaPriceInfo.price);
			Sexy::OutputDebugStrF("ghzhou StorePanelUI gacha Dimand once no free");
		}
		gLawnApp->ShowGachaUI("gacha_diamond", !canFree);
		gMessageRouter->Post(&Message::EventPurchase, metrics, gLawnApp->m_gachaPriceInfo.result);
		gMessageRouter->Post(&Message::ChangeStoreDisplayerButton);
		delete metrics;
	}
}
