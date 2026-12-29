//
//  GameplayTableInserter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "MetricsCollector.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "SexyAppFramework/MetricsManager.h"

/////////////// Lifecycle ///////////////

GameplayTableInserter::GameplayTableInserter(Sexy::MetricsManager* i_metricsManager, const std::string& i_environment, const std::string& i_sessionID, const std::string& i_gameID)
	: MetricsRecordInserter(i_metricsManager, "Gameplay", "1.0")
{
	Add("Environment", i_environment);
	Add("DeviceID", m_metricsManager->DeviceId());
	Add("SNSUserID", MetricsCollectorNameSpace::GetSNSUserID());
	Add("Connected", MetricsCollectorNameSpace::IsFBConnected());
	Add("PvZPopCapID", MetricsCollectorNameSpace::GetPCPID());
	Add("PvZPopCapIDSubtype", Sexy::SexyStringToUTF8String(ProfileMgr::GetInstance().GetCurrentProfile()->GetName()));
	Add("SessionID", m_metricsManager->DeviceId().substr(0, 24) + i_sessionID);
}
