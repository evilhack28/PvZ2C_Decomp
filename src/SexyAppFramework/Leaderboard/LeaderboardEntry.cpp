//
//  LeaderboardEntry.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/LeaderboardManager.h"
#include "SexyAppFramework/Buffer.h"

namespace Sexy
{

/////////////// Fields ///////////////

bool LeaderboardEntry::HasField(const std::string &fieldId) const
{
	return GetField(fieldId) != NULL;
}

void LeaderboardEntry::SetField(const std::string &fieldId, const FieldData &d)
{
	for (FieldList::iterator anItr = mFields.begin(); anItr < mFields.end(); ++anItr)
	{
		if ((*anItr).first == fieldId)
		{
			(*anItr).second = d;
			return;
		}
	}
	mFields.push_back(FieldEntry(fieldId, d));
}

const LeaderboardEntry::FieldData* LeaderboardEntry::GetField(const std::string &fieldId) const
{
	for (FieldList::const_iterator anItr = mFields.begin(); anItr < mFields.end(); ++anItr)
	{
		if ((*anItr).first == fieldId)
			return &(*anItr).second;
	}
	return NULL;
}

/////////////// Values ///////////////

int32 LeaderboardEntry::GetIntValue(const std::string& fieldId) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::INT32)
		return aField->i;
	return -1;
}

int64 LeaderboardEntry::GetInt64Value(const std::string& fieldId) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::INT64)
		return aField->i64;
	return -1;
}

float LeaderboardEntry::GetFloatValue(const std::string& fieldId) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::FLOAT)
		return aField->f;
	return -1;
}

double LeaderboardEntry::GetDoubleValue(const std::string& fieldId) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::DOUBLE)
		return aField->d;
	return -1;
}

SexyString LeaderboardEntry::GetStringValue(const std::string& fieldId) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::STRING)
		return aField->s;
	return _S("");
}

bool LeaderboardEntry::GetBinaryValue(const std::string& fieldId, Buffer &b) const
{
	const FieldData* aField = GetField(fieldId);
	if (aField && aField->type == LeaderboardSchema::BINARY)
	{
		b.WriteBytes(aField->b, aField->bSize);
		return true;
	}
	return false;
}

}
