//
//  CharDataHashTable.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ImageFont.h"

namespace Sexy
{

/////////////// Lookup ///////////////

int CharDataHashTable::GetBucketIndex(SexyChar inChar)
{
	if (mOrderedHash)
		return inChar & HASH_BUCKET_MASK;

	const uint m = 0x5BD1E995;
	uint h = (inChar ^ 0xBEEFCAFE) * m;
	h ^= h >> 13;
	h *= m;
	h ^= h >> 15;
	return h & HASH_BUCKET_MASK;
}

CharData* CharDataHashTable::GetCharData(SexyChar inChar, bool inAllowAdd)
{
	uint aEntryIndex = GetBucketIndex(inChar);
	CharDataHashEntry* aEntry = &mHashEntries[aEntryIndex];
	if (aEntry->mChar == inChar && aEntry->mDataIndex != 0xffff)
		return &mCharData[aEntry->mDataIndex];

	if (aEntry->mChar == 0)
	{
		if (!inAllowAdd)
			return NULL;
		aEntry->mChar = inChar;
		aEntry->mDataIndex = mCharData.size();
		mCharData.push_back(CharData());
		CharData* aCharData = &mCharData[aEntry->mDataIndex];
		aCharData->mHashEntryIndex = aEntryIndex;
		return aCharData;
	}

	while (aEntry->mChar != inChar)
	{
		if (aEntry->mNext == 0xffffffff)
		{
			if (!inAllowAdd)
				return NULL;
			aEntry->mNext = (uint)mHashEntries.size();
			mHashEntries.push_back(CharDataHashEntry());
			aEntry = &mHashEntries[aEntryIndex];
			CharDataHashEntry* aNewEntry = &mHashEntries[aEntry->mNext];
			aNewEntry->mChar = inChar;
			aNewEntry->mDataIndex = mCharData.size();
			mCharData.push_back(CharData());
			CharData* aCharData = &mCharData[aNewEntry->mDataIndex];
			aCharData->mHashEntryIndex = aEntry->mNext;
			return aCharData;
		}
		aEntryIndex = aEntry->mNext;
		aEntry = &mHashEntries[aEntryIndex];
	}
	return &mCharData[aEntry->mDataIndex];
}

}
