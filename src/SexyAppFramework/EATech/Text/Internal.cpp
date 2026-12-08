//
//  Internal.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include <EAIO/EAFileDirectory.h>
#include <EAIO/PathString.h>
#include <EAStdC/EAString.h>

/////////////// Logic ///////////////

namespace EA
{

namespace IO
{

namespace Internal
{

	void FilterEntries(EntryFindData* pEntryFindData, const wchar_t* pFilterPattern)
	{
		Path::EnsureTrailingSeparator(pEntryFindData->mDirectoryPath, kMaxPathLength);

		if(pFilterPattern)
			EA::StdC::Strlcpy(pEntryFindData->mEntryFilterPattern, pFilterPattern, kMaxPathLength);
		else
		{
			pEntryFindData->mEntryFilterPattern[0] = '*';
			pEntryFindData->mEntryFilterPattern[1] = 0;
		}
	}

} // namespace Internal

} // namespace IO

} // namespace EA
