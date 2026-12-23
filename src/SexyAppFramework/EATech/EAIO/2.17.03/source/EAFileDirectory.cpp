//
//  EAFileDirectory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//
#include "SexyAppFramework/Common.h"

/////////////////////////////////////////////////////////////////////////////
// EAFileDirectory.cpp
//
// Copyright (c) 2003, Electronic Arts. All Rights Reserved.
// Created by Paul Pedriana, Maxis
//
// Implements file system directory searching and manipulation.
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAFileDirectory.h>
#include <EAIO/PathString.h>
#include <EAIO/FnEncode.h>
#include <EAIO/EAFnMatch.h>
#include <EAIO/EAFileUtil.h>
#include <coreallocator/icoreallocator_interface.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EABitTricks.h>
#include <EAStdC/EAAlignment.h>
#include <eathread/eathread.h>
#include EA_ASSERT_HEADER

		#include <jni.h>
	#include <sys/stat.h>
	#include <sys/types.h>
	#include <dirent.h>

#if (EASTDC_VERSION_N < 10801)
	#error EAStdC 1.08.01 or later is required to compile this version of EAIO. This is due to char32_t support in EAStdC 1.06.00+ and wchar_t support in 1.08.01+.
#endif

namespace EA
{

namespace IO
{

/// ENTRYLIST_NAME
///
/// Defines a default container name in the absence of a user-provided name.
///
#define ENTRYLIST_NAME "DirectoryIterator"

namespace Internal
{
	template<class T>
	T* Allocate(EA::Allocator::ICoreAllocator* pAllocator, const char* pName)
	{
		T* const pT = (T*)pAllocator->Alloc(sizeof(T), pName, 0, 0);
		if(pT)
			new(pT) T;
		return pT;
	}

	template<class T>
	void Free(EA::Allocator::ICoreAllocator* pAllocator, T* pT)
	{
		if(pT)
		{
			pT->~T();
			pAllocator->Free(pT);
		}
	}

	void FilterEntries(EntryFindData* pEntryFindData, const wchar_t* pFilterPattern);

} // namespace Internal

///////////////////////////////////////////////////////////////////////////////
// Read
//
size_t DirectoryIterator::Read(const wchar_t* pDirectory, EntryList& entryList, 
							 const wchar_t* pFilterPattern, int nDirectoryEntryFlags, 
							 size_t maxResultCount, bool bReadFileStat)
{
	EntryFindData entryFindData, *pEntryFindData;
	size_t        resultCount = 0;

	#if EASTL_NAME_ENABLED // If the EntryList doesn't have a unique name, we give it one here.
		if(entryList.get_allocator().get_name() && !strcmp(EASTL_LIST_DEFAULT_NAME, entryList.get_allocator().get_name()))
			entryList.get_allocator().set_name(ENTRYLIST_NAME);
	#endif

	entryFindData.mbReadFileStat = bReadFileStat;

	// Iterate entries.
	for(pEntryFindData = EntryFindFirst(pDirectory, pFilterPattern, &entryFindData); pEntryFindData && (resultCount < maxResultCount); )
	{
		if(!StrEq(pEntryFindData->mName, EA_DIRECTORY_CURRENT_W) && // If it is neither "./" nor "../"
		   !StrEq(pEntryFindData->mName, EA_DIRECTORY_PARENT_W))
		{
			if(pEntryFindData->mbIsDirectory) // If it's a directory...
			{
				if(nDirectoryEntryFlags & kDirectoryEntryDirectory) // If the user wants to enumerate directories...
				{
					resultCount++;

					entryList.push_back();
					Entry& entry = entryList.back();

					entry.mType             = kDirectoryEntryDirectory;
					entry.msName            = pEntryFindData->mName;
					entry.mCreationTime     = pEntryFindData->mCreationTime;
					entry.mModificationTime = pEntryFindData->mModificationTime;
					entry.mSize             = pEntryFindData->mSize;
				  //EA_ASSERT(entry.mSize < UINT64_C(10000000000)); // Sanity check.
				}
			}
			else    // Else it's a file.
			{
				if(nDirectoryEntryFlags & kDirectoryEntryFile) // If the user wants to enumerate files...
				{
					resultCount++;

					entryList.push_back();
					Entry& entry = entryList.back();

					entry.mType             = kDirectoryEntryFile;
					entry.msName            = pEntryFindData->mName;
					entry.mCreationTime     = pEntryFindData->mCreationTime;
					entry.mModificationTime = pEntryFindData->mModificationTime;
					entry.mSize             = pEntryFindData->mSize;
				  //EA_ASSERT(entry.mSize < UINT64_C(10000000000)); // Sanity check.
				}
			}
		}

		if(!EntryFindNext(pEntryFindData))
			break;
	}

	if(pEntryFindData)
	{
		EntryFindFinish(pEntryFindData); // This doesn't free pEntryFindData, as pEntryFindData == &entryFindData.

		if((nDirectoryEntryFlags & kDirectoryEntryParent) && (resultCount < maxResultCount))
		{
			// To do: We don't want to do this if the directory is a root directory. But how do we 
			// know for sure that we are at a root directory? Is it safe enough to compare to "/" on 
			// Unix-like systems and X:\\ on Microsoft systems? That seems reasonable, but what if 
			// the input pDirectory was a relative directory path and the user was dependent on the
			// system supporting relative paths?

			// if(the count of '/' and '\\' chars in pDirectory is > 1)
			{
				resultCount++;

				entryList.push_front();
				Entry& entry = entryList.front();

				entry.mType             = kDirectoryEntryDirectory;
				entry.msName            = EA_DIRECTORY_PARENT_W;
				entry.mCreationTime     = pEntryFindData->mCreationTime;
				entry.mModificationTime = pEntryFindData->mModificationTime;
				entry.mSize             = pEntryFindData->mSize;
			  //EA_ASSERT(entry.mSize < UINT64_C(10000000000)); // Sanity check.
			}
		}

		if((nDirectoryEntryFlags & kDirectoryEntryCurrent) && (resultCount < maxResultCount))
		{
			resultCount++;

			entryList.push_front();
			Entry& entry = entryList.front();

			entry.mType             = kDirectoryEntryDirectory;
			entry.msName            = EA_DIRECTORY_CURRENT_W;
			entry.mCreationTime     = pEntryFindData->mCreationTime;
			entry.mModificationTime = pEntryFindData->mModificationTime;
			entry.mSize             = pEntryFindData->mSize;
		  //EA_ASSERT(entry.mSize < UINT64_C(10000000000)); // Sanity check.
		}

	}

	return resultCount;
}



///////////////////////////////////////////////////////////////////////////////
// ReadRecursive
//
size_t DirectoryIterator::ReadRecursive(const wchar_t* pBaseDirectory, EntryList& entryList, const wchar_t* pFilterPattern, int nEntryTypeFlags, 
										bool bIncludeBaseDirectoryInSearch, bool bFullPaths, size_t maxResultCount, bool bReadFileStat)
{
	EA::IO::Path::PathStringW pathTemp;

	if(mnRecursionIndex++ == 0) // If being called for the first time...
	{
		#if EASTL_NAME_ENABLED // If the EntryList doesn't have a unique name, we give it one here.
			if(entryList.get_allocator().get_name() && !strcmp(EASTL_LIST_DEFAULT_NAME, entryList.get_allocator().get_name()))
			   entryList.get_allocator().set_name(ENTRYLIST_NAME);
		#endif

		mnListSize           = 0;
		mpBaseDirectory      = pBaseDirectory;
		mBaseDirectoryLength = (eastl_size_t)EA::StdC::Strlen(pBaseDirectory);
		if(!mBaseDirectoryLength || !IsFilePathSeparator(pBaseDirectory[mBaseDirectoryLength - 1]))
			mBaseDirectoryLength++;
	}

	if((nEntryTypeFlags & kDirectoryEntryFile) && 
	   (bIncludeBaseDirectoryInSearch || (mnRecursionIndex > 1)) && 
	   (mnListSize < maxResultCount))
	{
		// Add all files in the current directory into the list, using the filter pattern.
		const size_t additionCount = Read(pBaseDirectory, entryList, pFilterPattern, kDirectoryEntryFile, maxResultCount - mnListSize, bReadFileStat);

		EntryList::iterator it(entryList.end());
		eastl::advance(it, -(int32_t)(uint32_t)additionCount);

		for(; it != entryList.end(); ++it)
		{
			Entry& entry = *it;

			mnListSize++;

			const eastl_size_t savedLength = entry.msName.length();
			entry.msName.insert(0, pBaseDirectory);
			const eastl_size_t directoryEnd = entry.msName.length() - savedLength;

			if(directoryEnd && !IsFilePathSeparator(entry.msName[directoryEnd - 1]))
				entry.msName.insert(directoryEnd, 1, EA_FILE_PATH_SEPARATOR_W);

			if(!bFullPaths)
				entry.msName.erase(0, mBaseDirectoryLength);
		}
	}

	if(mnListSize < maxResultCount)
	{
		// To do: Find a way to avoid this temporary list.
		// Since the list is only a list of directories under the 
		// current directory, it shouldn't need all that many entries.
		EntryList entryListTemp(entryList.get_allocator());

		// Add all directories in the current directory into the list, ignoring the filter pattern.
		Read(pBaseDirectory, entryListTemp, NULL, kDirectoryEntryDirectory, kMaxEntryCountDefault, bReadFileStat);

		for(EntryList::iterator it = entryListTemp.begin(); (it != entryListTemp.end()) && (mnListSize < maxResultCount); ++it)
		{
			const Entry& entry = *it; 

			pathTemp.assign( pBaseDirectory );
			EA::IO::Path::Append( pathTemp, entry.msName.c_str() );  // This previously was Join but Join was calling Normalize, which was modifying the pBaseDirectory part of the path string, and we don't want that messed with. Actually we don't need any normalization.

			//ConcatenatePathComponents(pathTemp, pBaseDirectory, entry.msName.c_str());

			// Possibly add this directory to the entry list.
			if(nEntryTypeFlags & kDirectoryEntryDirectory)
			{
				if(!pFilterPattern || FnMatch(pFilterPattern, entry.msName.c_str(), kFNMCaseFold))
				{
					mnListSize++;
					entryList.push_back();
					Entry& listEntry = entryList.back();
					listEntry.mType  = kDirectoryEntryDirectory;
					listEntry.msName = pathTemp.c_str();

					if(!bFullPaths)
						listEntry.msName.erase(0, mBaseDirectoryLength);
				}
			}

			// Now recursively read the subdirectory.
			ReadRecursive(pathTemp.c_str(), entryList, pFilterPattern, nEntryTypeFlags, true, bFullPaths, maxResultCount, bReadFileStat);
		}
	}

	mnRecursionIndex--;

	return mnListSize;
}


template <typename T>
size_t ReadRecursiveImpl(DirectoryIterator *_this, const T* pBaseDirectory, EA::IO::DirectoryIterator::EntryList& entryList, const T* pFilterPattern, int nEntryTypeFlags, 
						 bool bIncludeBaseDirectoryInSearch, bool bFullPaths, size_t maxResultCount, bool bReadFileStat)
{
	// TODO - Most part of this code could be merged with EntryFindFirstImpl
	wchar_t directoryPathBuffer[kMaxPathLength];
	wchar_t filterPatternBuffer[kMaxPathLength];
	wchar_t *pConvertedFilterPattern = NULL;

	int directoryPathConversionResult = EA::StdC::Strlcpy(directoryPathBuffer, pBaseDirectory, kMaxPathLength);
	bool directoryPathConversionSucceeded = directoryPathConversionResult >= 0 && directoryPathConversionResult < kMaxPathLength;
		
	int filterPatternConversionResult;
	bool filterPatternConversionSucceeded = true;

	if (pFilterPattern)
	{
		filterPatternConversionResult = EA::StdC::Strlcpy(filterPatternBuffer, pFilterPattern, kMaxPathLength);
		filterPatternConversionSucceeded = filterPatternConversionResult >= 0 && filterPatternConversionResult < kMaxPathLength;
		pConvertedFilterPattern = filterPatternBuffer;
	}

	if (directoryPathConversionSucceeded && filterPatternConversionSucceeded)
	{
		return _this->ReadRecursive(directoryPathBuffer, entryList, pConvertedFilterPattern, nEntryTypeFlags, bIncludeBaseDirectoryInSearch, bFullPaths, maxResultCount, bReadFileStat);
	}

	return 0;
}

size_t DirectoryIterator::ReadRecursive(const char* pBaseDirectory, EntryList& entryList, const char* pFilterPattern, int nDirectoryEntryFlags, 
										bool bIncludeBaseDirectoryInSearch, bool bFullPaths, size_t maxResultCount, bool bReadFileStat)
{
	return ReadRecursiveImpl<char>(this, pBaseDirectory, entryList, pFilterPattern, nDirectoryEntryFlags, bIncludeBaseDirectoryInSearch, bFullPaths, maxResultCount, bReadFileStat);
}


#if EA_WCHAR_UNIQUE || EA_WCHAR_SIZE == 4
	size_t DirectoryIterator::ReadRecursive(const char16_t* pBaseDirectory, EntryList& entryList, const char16_t* pFilterPattern, int nDirectoryEntryFlags, 
											bool bIncludeBaseDirectoryInSearch, bool bFullPaths, size_t maxResultCount, bool bReadFileStat)
	{
		return ReadRecursiveImpl<char16_t>(this, pBaseDirectory, entryList, pFilterPattern, nDirectoryEntryFlags, bIncludeBaseDirectoryInSearch, bFullPaths, maxResultCount, bReadFileStat);
	}
#endif

	
#if EA_WCHAR_UNIQUE || EA_WCHAR_SIZE == 2
	size_t DirectoryIterator::ReadRecursive(const char32_t* pBaseDirectory, EntryList& entryList, const char32_t* pFilterPattern, int nDirectoryEntryFlags, 
											bool bIncludeBaseDirectoryInSearch, bool bFullPaths, size_t maxResultCount, bool bReadFileStat)
	{
		return ReadRecursiveImpl<char32_t>(this, pBaseDirectory, entryList, pFilterPattern, nDirectoryEntryFlags, bIncludeBaseDirectoryInSearch, bFullPaths, maxResultCount, bReadFileStat);
	}
#endif

#undef ENTRYLIST_NAME

									  

		// include the header in the EA::IO namespace
		#ifndef ASSETMANAGER_INIT_FAILURE_MESSAGE
			#define ASSETMANAGER_INIT_FAILURE_MESSAGE "Note: EAIO.Startup(activityInstance) must be called from Java prior to accessing appbundle files."
		#endif
		#include <../source/Android/assetmanagerjni.h>

		
		// The mPlatformHandle is set to point to this variable when the EntryFindData structure is
		// created for a appbundle:/ directory.  This avoids an expensive string operation to see
		// if the original directory was an appbundle directory.
		static char AndroidAppBundleEntryIndicator;

		struct AndroidEntryFindData
		{
			jobject list;
			int     curListIndex;
		};

		static EntryFindData* AndroidEntryFindNext(const AutoJNIEnv& autoEnv, EntryFindData* pEntryFindData)
		{
			AndroidEntryFindData* pAndroidData = reinterpret_cast<AndroidEntryFindData*>(pEntryFindData->mPlatformData);
			wchar_t* entryName = pEntryFindData->mName;

			for(;;)
			{
				if(AssetManagerJNI::GetListElement(autoEnv, pAndroidData->list, pAndroidData->curListIndex, entryName, kMaxPathLength))
				{
					pAndroidData->curListIndex++;   // Move to the next element

					// HACK
					// There doesn't seem to currently be a nice efficient way to determine if an entry is a directory
					// or not. So we make the assumption that any entry name without an extension (e.g. .jpg) is a directory.
					wchar_t* pFileExtension = Path::GetFileExtension(entryName);

					if(*pFileExtension)
					{
						pEntryFindData->mbIsDirectory = false;
					}
					else
					{
						pEntryFindData->mbIsDirectory = true;
						pFileExtension[0] = '/';
						pFileExtension[1] = '\0';
					}

					if((pEntryFindData->mEntryFilterPattern[0] == 0) ||
						FnMatch(pEntryFindData->mEntryFilterPattern, entryName, kFNMNone))
					{
						// Return the item if it passes the filter
						return pEntryFindData;
					}
				}
				else
				{
					// There are no more items available so return NULL to indicate completion.
					return NULL;
				}
			}
		}

		static void AndroidEntryFindFinish(const AutoJNIEnv &autoEnv, EntryFindData* pEntryFindData)
		{
			using namespace Internal;

			AndroidEntryFindData* pAndroidData = reinterpret_cast<AndroidEntryFindData*>(pEntryFindData->mPlatformData);
			AssetManagerJNI::FreeList(autoEnv, pAndroidData->list);

			if(pEntryFindData->mbIsAllocated)
				Free(EA::IO::GetAllocator(), pEntryFindData);
		}

		static EntryFindData* AndroidEntryFindFirst(const wchar_t* pDirectoryPath, const wchar_t* pFilterPattern, EntryFindData* pEntryFindData)
		{
			using namespace Internal;

			AutoJNIEnv     autoEnv;
			const wchar_t* path = pDirectoryPath + APPBUNDLE_PATH_PREFIX_LENGTH;
			jobject        list = AssetManagerJNI::List(autoEnv, path, EA::StdC::Strlen(path));

			if(list)
			{
				if(!pEntryFindData)
				{
					pEntryFindData = Allocate<EntryFindData>(IO::GetAllocator(), EAIO_ALLOC_PREFIX "EAFileDirectory/EntryFindData");
					memset(pEntryFindData, 0, sizeof(EntryFindData));   // Clear fields of structure
					pEntryFindData->mbIsAllocated = true;
				}
				else
				{
					memset(pEntryFindData, 0, sizeof(EntryFindData));   // Clear fields of structure
				}

				pEntryFindData->mPlatformHandle = reinterpret_cast<uintptr_t>(&AndroidAppBundleEntryIndicator);
				AndroidEntryFindData* pAndroidData = reinterpret_cast<AndroidEntryFindData*>(pEntryFindData->mPlatformData);

				FilterEntries(pEntryFindData, pFilterPattern);

				pAndroidData->list = list;
				pAndroidData->curListIndex = 0;
				EntryFindData* result = AndroidEntryFindNext(autoEnv, pEntryFindData);

				if(!result)
					AndroidEntryFindFinish(autoEnv, pEntryFindData);

				return result;
			}

			return NULL;
		}

		static EntryFindData* AndroidEntryFindNext(EntryFindData* pEntryFindData)
		{
			AutoJNIEnv autoEnv;
			return AndroidEntryFindNext(autoEnv, pEntryFindData);
		}

		static void AndroidEntryFindFinish(EntryFindData* pEntryFindData)
		{
			AutoJNIEnv autoEnv;
			return AndroidEntryFindFinish(autoEnv, pEntryFindData);
		}

	EAIO_API EntryFindData* EntryFindFirst(const wchar_t* pDirectoryPath, const wchar_t* pFilterPattern, EntryFindData* pEntryFindData)
	{
		using namespace Internal;

		EA_ASSERT(pDirectoryPath);
		if(pDirectoryPath[0] || (!pFilterPattern || pFilterPattern[0]))
		{
			Path::PathString8 directory8;
			Path::PathString8 filePattern8;

			// Measure how many UTF-8 chars we'll need (EASTL factors-in a hidden + 1 for NULL terminator)
			size_t nCharsNeeded = EA::StdC::Strlcpy((char*)NULL, pDirectoryPath, 0);
			directory8.resize(nCharsNeeded);
			EA::StdC::Strlcpy(&directory8[0], pDirectoryPath, nCharsNeeded + 1);

			if(strstr(directory8.c_str(), APPBUNDLE_PATH_PREFIX) == directory8.c_str()) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
			{
				return AndroidEntryFindFirst(pDirectoryPath, pFilterPattern, pEntryFindData);
			}
			else
			{
				DIR* const dir = opendir(directory8.c_str());

				if(!dir)
					return NULL;

				// Follow windows semantics: don't distinguish between an empty directory and not finding anything.
				dirent  dirEntryDataStorage;
				dirent* dirEntryData = &dirEntryDataStorage;
				dirent* dirEntry;
				bool    bPatternMatch = false;

				do
				{
					if((readdir_r(dir, dirEntryData, &dirEntry) != 0) || !dirEntry)
					{
						closedir(dir);
						return NULL;
					}

					if((strcmp(dirEntry->d_name, ".")  != 0) &&
					   (strcmp(dirEntry->d_name, "..") != 0))
					{
						if(pFilterPattern)
							EA::StdC::Strlcpy<Path::PathString8, const wchar_t>(filePattern8, pFilterPattern);

						bPatternMatch = !pFilterPattern || FnMatch(filePattern8.c_str(), dirEntry->d_name, kFNMNone);
					}
				} while(!bPatternMatch);

				if(!pEntryFindData)
				{
					pEntryFindData = Allocate<EntryFindData>(IO::GetAllocator(), EAIO_ALLOC_PREFIX "EAFileDirectory/EntryFindData");
					pEntryFindData->mbIsAllocated = true;
				}

				EA::StdC::Strlcpy(pEntryFindData->mName, dirEntry->d_name, EAArrayCount(pEntryFindData->mName));
				pEntryFindData->mbIsDirectory = (dirEntry->d_type == DT_DIR);

				if(pEntryFindData->mbIsDirectory)
					Path::EnsureTrailingSeparator(pEntryFindData->mName, kMaxPathLength);

				EA::StdC::Strlcpy(pEntryFindData->mDirectoryPath, pDirectoryPath, EAArrayCount(pEntryFindData->mDirectoryPath)); // Copy wchar_t to wchar_t

				// mCreationTime / mModificationTime / mSize
				pEntryFindData->mCreationTime     = 0;
				pEntryFindData->mModificationTime = 0;
				pEntryFindData->mSize             = 0;

				if(pEntryFindData->mbReadFileStat)
				{
					Path::PathString8 path8;
					ConvertPath(path8, pEntryFindData->mDirectoryPath); // This conversion always succeeds because wchar_t strings are always valid, and PathString8 can expand to any size.
					path8 += dirEntry->d_name;

					struct stat tempStat;
					const int result = stat(path8.c_str(), &tempStat);
					if(result == 0)
					{
						pEntryFindData->mCreationTime = (time_t)tempStat.st_ctime;
						pEntryFindData->mModificationTime = (time_t)tempStat.st_mtime;
						pEntryFindData->mSize = (uint64_t)tempStat.st_size;
					}
				}

				// Clean up and return
				FilterEntries(pEntryFindData, pFilterPattern);

				pEntryFindData->mPlatformHandle = (uintptr_t)dir;

				return pEntryFindData;
			}
		}

		return NULL;
	}

	EAIO_API EntryFindData* EntryFindNext(EntryFindData* pEntryFindData)
	{
		if(pEntryFindData)
		{
			if(pEntryFindData->mPlatformHandle == reinterpret_cast<uintptr_t>(&AndroidAppBundleEntryIndicator))
				return AndroidEntryFindNext(pEntryFindData);

			// Unix defines DIR as an opaque pointer whose type is undefined. It would be useful to verify that in code here.
			// EA_COMPILETIME_ASSERT(sizeof(DIR) <= sizeof(pEntryFindData->mPlatformData));
			DIR* const dir = (DIR*)pEntryFindData->mPlatformHandle;

			dirent  dirEntryDataStorage;
			dirent* dirEntryData = &dirEntryDataStorage;
			dirent* dirEntry;

			if(readdir_r(dir, dirEntryData, &dirEntry) != 0)
				return NULL; // If no directory entry matches the user-specified pattern, we'll usually be exiting via this line due to (dirEntry == NULL).

			Path::PathString8 filePattern8;

			while(dirEntry)
			{
				if(pEntryFindData->mEntryFilterPattern[0])
					EA::StdC::Strlcpy<Path::PathString8, const wchar_t>(filePattern8, pEntryFindData->mEntryFilterPattern);

				if(!pEntryFindData->mEntryFilterPattern[0] || FnMatch(filePattern8.c_str(), dirEntry->d_name, kFNMNone)) // If there is no filter pattern or if the filter pattern matches...
				{
					EA::StdC::Strlcpy(pEntryFindData->mName, dirEntry->d_name, EAArrayCount(pEntryFindData->mName));
					pEntryFindData->mbIsDirectory = (dirEntry->d_type == DT_DIR);

					if(pEntryFindData->mbIsDirectory)
						Path::EnsureTrailingSeparator(pEntryFindData->mName, kMaxPathLength);

					// mCreationTime / mModificationTime / mSize
					pEntryFindData->mCreationTime     = 0;
					pEntryFindData->mModificationTime = 0;
					pEntryFindData->mSize             = 0;

					if(pEntryFindData->mbReadFileStat)
					{
						Path::PathString8 path8;
						ConvertPath(path8, pEntryFindData->mDirectoryPath);
						path8 += dirEntry->d_name;

						struct stat tempStat;
						const int result = stat(path8.c_str(), &tempStat);
						if(result == 0)
						{
							pEntryFindData->mCreationTime = (time_t)tempStat.st_ctime;
							pEntryFindData->mModificationTime = (time_t)tempStat.st_mtime;
							pEntryFindData->mSize = (uint64_t)tempStat.st_size;
						}
					}

					// Clean up and return
					return pEntryFindData;
				}

				if(readdir_r(dir, dirEntryData, &dirEntry) != 0)
					return NULL;
			}
		}

		return NULL;
	}

	EAIO_API void EntryFindFinish(EntryFindData* pEntryFindData)
	{
		using namespace Internal;

		if(pEntryFindData)
		{
			if(pEntryFindData->mPlatformHandle == reinterpret_cast<uintptr_t>(&AndroidAppBundleEntryIndicator))
			{
				AndroidEntryFindFinish(pEntryFindData);
				return;
			}

			DIR* dir = (DIR*)pEntryFindData->mPlatformHandle;

			if(dir)
				closedir(dir);

			if(pEntryFindData->mbIsAllocated)
				Free(EA::IO::GetAllocator(), pEntryFindData);
		}
	}

	template<typename T>
	EntryFindData* EntryFindFirstImpl(const T* pDirectoryPath, const T* pFilterPattern, EntryFindData* pEntryFindData)
	{
		// TODO - Most part of this code could be merged with ReadRecursiveImpl
		wchar_t directoryPathBuffer[kMaxPathLength];
		wchar_t filterPatternBuffer[kMaxPathLength];
		wchar_t *pConvertedFilterPattern = NULL;

		int directoryPathConversionResult = EA::StdC::Strlcpy(directoryPathBuffer, pDirectoryPath, kMaxPathLength);
		bool directoryPathConversionSucceeded = directoryPathConversionResult >= 0 && directoryPathConversionResult < kMaxPathLength;
		
		int filterPatternConversionResult;
		bool filterPatternConversionSucceeded = true;

		if (pFilterPattern)
		{
			filterPatternConversionResult = EA::StdC::Strlcpy(filterPatternBuffer, pFilterPattern, kMaxPathLength);
			filterPatternConversionSucceeded = filterPatternConversionResult >= 0 && filterPatternConversionResult < kMaxPathLength;
			pConvertedFilterPattern = filterPatternBuffer;
		}

		if (directoryPathConversionSucceeded && filterPatternConversionSucceeded)
		{
			return EntryFindFirst(directoryPathBuffer, pConvertedFilterPattern, pEntryFindData);
		}

		return NULL;
	}

	EntryFindData* EntryFindFirst(const char*   pDirectoryPath, const char*  pFilterPattern, EntryFindData* pEntryFindData)
	{
		return EntryFindFirstImpl<char>(pDirectoryPath, pFilterPattern, pEntryFindData);
	}

	#if EA_WCHAR_UNIQUE || EA_WCHAR_SIZE == 4
		EntryFindData* EntryFindFirst(const char16_t*  pDirectoryPath, const char16_t* pFilterPattern, EntryFindData* pEntryFindData)
		{
			return EntryFindFirstImpl<char16_t>(pDirectoryPath, pFilterPattern, pEntryFindData);
		}
	#endif

	#if EA_WCHAR_UNIQUE || EA_WCHAR_SIZE == 2
		EntryFindData* EntryFindFirst(const char32_t*  pDirectoryPath, const char32_t* pFilterPattern, EntryFindData* pEntryFindData)
		{
			return EntryFindFirstImpl<char32_t>(pDirectoryPath, pFilterPattern, pEntryFindData);
		}
	#endif

} // namespace IO

} // namespace EA
