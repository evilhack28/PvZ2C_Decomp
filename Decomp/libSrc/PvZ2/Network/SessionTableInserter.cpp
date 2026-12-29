//
//  SessionTableInserter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "MetricsCollector.h"
#include "ProfileMgr.h"
#include "ProfileUtils.h"
#include "PlayerInfo.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/MetricsManager.h"
#include "SexyAppFramework/IDiagDriver.h"

/////////////// Lifecycle ///////////////

SessionTableInserter::SessionTableInserter(Sexy::MetricsManager* i_metricsManager, const std::string& i_environment, const std::string& i_sessionID, const std::string& i_gameID)
	: MetricsRecordInserter(i_metricsManager, "SessionStart", "1.0")
{
	Sexy::IDiagDriver* diag = Sexy::gSexyAppBase->mDiagDriver;
	Add("Environment", i_environment);
	Add("OSVersion", std::string(diag->GetInfoStringSafe(Sexy::IDiagDriver::INFO_OSVersion)));
	Add("HardwareVersion", std::string(diag->GetInfoStringSafe(Sexy::IDiagDriver::INFO_HardwareModel)));
	Add("SNSUserID", MetricsCollectorNameSpace::GetSNSUserID());
	Add("Connected", MetricsCollectorNameSpace::IsFBConnected());
	Add("PvZPopCapID", MetricsCollectorNameSpace::GetPCPID());
	Add("PvZPopCapIDSubtype", Sexy::SexyStringToUTF8String(ProfileUtils::Profile()->GetName()));
	Add("DeviceID", m_metricsManager->DeviceId());
	Add("SessionID", m_metricsManager->DeviceId().substr(0, 24) + i_sessionID);
	Add("Gender", MetricsCollectorNameSpace::GetUserGender());
	Add("NumFBFriends", MetricsCollectorNameSpace::GetNumFacebookFriends());
	Add("TotalLevelsCompleted", ProfileUtils::CompletedLevelCount(ProfileMgr::GetInstance().GetCurrentProfile()));
}
