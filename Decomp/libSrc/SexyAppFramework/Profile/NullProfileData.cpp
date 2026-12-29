//
//  NullProfileData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/drivers/profile/NullProfileDriver.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

NullProfileData::NullProfileData()
{
	mName = _S("Test Profile");
	mGamepadIndex = 0;
}

/////////////// Accessors ///////////////

uint32 NullProfileData::GetId()
{
	return 0;
}

const SexyString &NullProfileData::GetName()
{
	return mName;
}

uint8 NullProfileData::GetGamepadIndex() const
{
	return mGamepadIndex;
}

void NullProfileData::SetGamepadIndex(uint8 gamepad)
{
	mGamepadIndex = gamepad;
}

Image *NullProfileData::GetPlayerIcon()
{
	return NULL;
}

/////////////// Load / Save ///////////////

EProfileIOState NullProfileData::LoadDetails()
{
	return PROFILE_IO_SUCCESS;
}

bool NullProfileData::IsLoading()
{
	return false;
}

bool NullProfileData::IsLoaded()
{
	return true;
}

EProfileIOState NullProfileData::SaveDetails()
{
	return PROFILE_IO_SUCCESS;
}

bool NullProfileData::IsSaving()
{
	return false;
}

bool NullProfileData::IsSaved()
{
	return true;
}

bool NullProfileData::ReadSummary(const Buffer &theData)
{
	return true;
}

bool NullProfileData::WriteSummary(Buffer &theData)
{
	return true;
}

void NullProfileData::DeleteUserFiles()
{
}

}
