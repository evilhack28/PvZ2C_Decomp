//
//  JoustAPIResponseMatch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "JoustDataPackets.h"
#include "JoustUtils.h"
#include "SexyAppFramework/Base64.h"

/////////////// Debug ///////////////

std::string JoustAPIResponseMatch::ToString() const
{
	Sexy::Buffer aDecoded;
	Sexy::Base64 aBase64;
	aBase64.Decode(&aDecoded, &ReplayData);
	return Sexy::StrFormat("%s [matchid %s]\n[opponentid %s (name %d, avatar %d)]\n [league %d] [seed %s] [replaybytes %d] [score %d] [replay valid %s]", JoustUtils::ConvertContextToString(Context).c_str(), MatchID.c_str(), OpponentID.c_str(), Sexy::WStringToString(OpponentName).c_str(), OpponentAvatar, League, LevelSeed.c_str(), ReplayData.GetDataLen(), Score, "YES");
}
