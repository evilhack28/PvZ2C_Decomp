//
//  ProfileManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ProfileManager.h"
#include "SexyAppFramework/IProfileDriver.h"
#include "SexyAppFramework/SexyAppBase.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

ProfileManager::ProfileManager(ProfileEventListener *listener)
{
	mListener = listener;
}

ProfileManager::~ProfileManager()
{
}

bool ProfileManager::Init()
{
	return true;
}

void ProfileManager::Update()
{
	gSexyAppBase->mProfileDriver->Update();
}

/////////////// Profiles ///////////////

uint32 ProfileManager::GetNumProfiles()
{
	return gSexyAppBase->mProfileDriver->GetNumProfiles();
}

UserProfile* ProfileManager::GetProfile(int index)
{
	return gSexyAppBase->mProfileDriver->GetProfile(index);
}

UserProfile* ProfileManager::GetProfile(const SexyString &theName)
{
	return gSexyAppBase->mProfileDriver->GetProfile(theName);
}

UserProfile* ProfileManager::GetAnyProfile()
{
	return gSexyAppBase->mProfileDriver->GetAnyProfile();
}

void ProfileManager::ClearProfiles()
{
	gSexyAppBase->mProfileDriver->ClearProfiles();
}

UserProfile* ProfileManager::AddProfile(const SexyString &theName)
{
	return gSexyAppBase->mProfileDriver->AddProfile(theName);
}

bool ProfileManager::DeleteProfile(const SexyString &theName)
{
	return gSexyAppBase->mProfileDriver->DeleteProfile(theName);
}

bool ProfileManager::RenameProfile(const SexyString &theOldName, const SexyString &theNewName)
{
	return gSexyAppBase->mProfileDriver->RenameProfile(theOldName, theNewName);
}

/////////////// Listener ///////////////

uint32 ProfileManager::GetProfileVersion()
{
	return mListener->GetProfileVersion();
}

ProfileEventListener *ProfileManager::GetListener()
{
	return mListener;
}

UserProfile *ProfileManager::CreateUserProfile()
{
	return mListener->CreateUserProfile();
}

}
