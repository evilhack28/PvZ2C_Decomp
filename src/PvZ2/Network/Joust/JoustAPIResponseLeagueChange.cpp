//
//  JoustAPIResponseLeagueChange.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "JoustDataPackets.h"

/////////////// Debug ///////////////

SexyString JoustAPIResponseLeagueChange::ToString() const
{
	return Sexy::UTF8StringToWString(Sexy::StrFormat("LeagueChange [hasChanged %s] [newleague %d] [prevleague %d]\n", HasLeagueChangeEvent ? "YES" : "NO", NewLeague, PreviousLeague));
}
