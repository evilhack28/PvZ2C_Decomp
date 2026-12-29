//
//  JoustAPIResponse.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "JoustDataPackets.h"
#include "JoustUtils.h"

/////////////// Debug ///////////////

std::string JoustAPIResponse::ToString() const
{
	return Sexy::StrFormat("%s", JoustUtils::ConvertContextToString(Context).c_str());
}
