//
//  FieldData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/LeaderboardManager.h"
#include "SexyAppFramework/Buffer.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

LeaderboardEntry::FieldData::FieldData()
{
	type = LeaderboardSchema::INVALID;
}

LeaderboardEntry::FieldData::FieldData(int32 value)
{
	type = LeaderboardSchema::INT32;
	i = value;
}

LeaderboardEntry::FieldData::FieldData(int64 value)
{
	type = LeaderboardSchema::INT64;
	i64 = value;
}

LeaderboardEntry::FieldData::FieldData(float value)
{
	type = LeaderboardSchema::FLOAT;
	f = value;
}

LeaderboardEntry::FieldData::FieldData(double value)
{
	type = LeaderboardSchema::DOUBLE;
	d = value;
}

LeaderboardEntry::FieldData::FieldData(const SexyString &value)
{
	type = LeaderboardSchema::STRING;
	sSize = value.length();
	wcscpy(s, value.c_str());
}

LeaderboardEntry::FieldData::FieldData(const Buffer &value)
{
	type = LeaderboardSchema::BINARY;
	bSize = value.GetDataLen();
	memcpy(b, value.GetDataPtr(), bSize);
}

}
