//
//  LeaderboardManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/LeaderboardManager.h"
#include "SexyAppFramework/ILeaderboardDriver.h"
#include "SexyAppFramework/SexyAppBase.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

LeaderboardManager::LeaderboardManager()
{
	mReadSize = -1;
}

LeaderboardManager::~LeaderboardManager()
{
}

void LeaderboardManager::Update()
{
	gSexyAppBase->mLeaderboardDriver->Update();
	for (LeaderboardList::iterator anItr = mLeaderboards.begin(); anItr < mLeaderboards.end(); ++anItr)
		(*anItr)->Update();
}

/////////////// Schemas ///////////////

void LeaderboardManager::RegisterSchema(LeaderboardId id, LeaderboardSchema *schema)
{
	gSexyAppBase->mLeaderboardDriver->RegisterSchema(id, schema);
}

const LeaderboardSchema *LeaderboardManager::GetSchema(LeaderboardId id)
{
	return gSexyAppBase->mLeaderboardDriver->GetSchema(id);
}

/////////////// Leaderboards ///////////////

Leaderboard *LeaderboardManager::CreateLeaderboard(UserProfile *profile, LeaderboardId viewId, const std::string &secondaryId, Leaderboard::Type type, LeaderboardEntry *estmatedEntry)
{
	OutputDebugStrF("In CreateLeaderboard -- Num Leaderboards: %d\n", mLeaderboards.size());
	mLeaderboards.push_back(new Leaderboard(profile, viewId, secondaryId, type, estmatedEntry));
	return mLeaderboards.back();
}

void LeaderboardManager::RemoveLeaderboard(Leaderboard *l)
{
	LeaderboardList::iterator anItr = std::find(mLeaderboards.begin(), mLeaderboards.end(), l);
	if (anItr != mLeaderboards.end())
		mLeaderboards.erase(anItr);
}

}
