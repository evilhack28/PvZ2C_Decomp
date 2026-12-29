//
//  JoustAPIResponseDashboard.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "JoustDataPackets.h"
#include "JoustUtils.h"

/////////////// Debug ///////////////

std::string JoustAPIResponseDashboard::ToString() const
{
	return Sexy::StrFormat("%s [crowns %d] [league %d] [winstreak %d] [totwins %d] [nameid %d] [iconid %d]\n[tournamentid %ld] [enddate %s]", JoustUtils::ConvertContextToString(Context).c_str(), PlayerCrowns, PlayerLeague, PlayerWinStreak, PlayerTotalWins, PlayerAvatarNameID, PlayerAvatarIconID, Tournament.ID, strtok(ctime(&Tournament.EndTime), "\n"));
}
