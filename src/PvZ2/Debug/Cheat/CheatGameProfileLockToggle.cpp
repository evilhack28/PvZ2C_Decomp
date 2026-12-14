//
//  CheatGameProfileLockToggle.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-18.
//

#include "SexyAppFramework/Common.h"

#include "PVZCheats.h"
#include "ProfileMgr.h"

/////////////// Accessors ///////////////

bool CheatGameProfileLockToggle::GetValue() const
{
	if (!ProfileMgr::GetInstance().HasValidProfile())
	{
		return false;
	}
	return ProfileMgr::GetInstance().GetReadOnlyMode();
}

/////////////// Reflection ///////////////

bool CheatGameProfileLockToggle::IsAbstract() const
{
	return false;
}

RtClass* CheatGameProfileLockToggle::GetClass() const
{
	return StaticGetClass();
}
