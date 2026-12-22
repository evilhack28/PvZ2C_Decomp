//
//  IO.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//
#include "SexyAppFramework/Common.h"
/////////////////////////////////////////////////////////////////////////////
// EAFileUtil.cpp
// 
// Copyright (c) 2007, Electronic Arts. All Rights Reserved.
// Created by Paul Pedriana, Maxis
//
// Implements various file and directory manipulation functions.
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAFileBase.h>
#include <EAIO/EAFileDirectory.h>
#include <EAIO/EAFileStream.h>
#include <EAIO/EAFileUtil.h>
#include <EAIO/PathString.h>
#include <EAIO/FnEncode.h>
#include <EAIO/EAFnMatch.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EAProcess.h>
#include <EAStdC/EASprintf.h>
#include <string.h>
#include <time.h>
#include <eathread/eathread.h>
#include EA_ASSERT_HEADER

	#include <stdio.h>
	#include <errno.h>
	#include <fcntl.h>
	#include <unistd.h>
	#if defined(EA_HAVE_SYS_STAT_H)
		#include <sys/stat.h>
	#endif
	#include <sys/types.h>
	#if defined(EA_HAVE_UTIME_H)
		#include <utime.h>        // Some systems may require <sys/utime.h>
	#endif
	#if defined(EA_HAVE_STATVFS_H)
		#include <sys/statvfs.h>
	#endif
		#include <sys/statfs.h>

		namespace EA{
			namespace IO{
				// Include this within the EA::IO namespace.
				#ifndef ASSETMANAGER_INIT_FAILURE_MESSAGE
					#define ASSETMANAGER_INIT_FAILURE_MESSAGE "Note: EAIO.Startup(activityInstance) must be called from Java prior to accessing appbundle files."
				#endif
				#include <../source/Android/assetmanagerjni.h>
			}
		}

	// Some libraries don't define all access identifiers.
	#ifndef S_IRUSR
		#define S_IRWXU 00700
		#define S_IRUSR 00400
		#define S_IWUSR 00200
		#define S_IXUSR 00100
	#endif
	#ifndef S_IRGRP
		#define S_IRWXG 00070
		#define S_IRGRP 00040
		#define S_IWGRP 00020
		#define S_IXGRP 00010
	#endif
	#ifndef S_IROTH
		#define S_IRWXO 00007
		#define S_IROTH 00004
		#define S_IWOTH 00002
		#define S_IXOTH 00001
	#endif

///////////////////////////////////////////////////////////////////////////////
// EAIO_MKSTEMPS_AVAILABLE
//
// http://linux.die.net/man/3/mkstemp
//
	#define EAIO_MKSTEMPS_AVAILABLE 0

namespace
{
	#if (EAIO_MKSTEMPS_AVAILABLE == 0) // We use EAIOTime and EAIORand in the case that we can't use mkstemps.

		// Returns seconds, though unlike the C time() function this function doesn't 
		// need to return time based off of 1/1/1970.
		time_t EAIOTime()
		{
			time_t nTime = time(NULL);
			return nTime;
		}

		uint32_t EAIORand()
		{
			// This randomization code is borrowed from the EAStdC package.
			static uint32_t seed = 0;

			if(seed == 0)
			{
				seed = (uint32_t)EAIOTime();
				if(seed == 0)
					seed = 0x13572468;
			}

			const uint64_t nResult64 = (seed * (uint64_t)1103515245) + 12345;
			seed = (uint32_t)nResult64;

			return (uint32_t)(nResult64 >> 16);
		}
		
	#endif
} // namespace

#if (EASTDC_VERSION_N < 10601) // Newer versions of EAStdC have this built-in.
	namespace EA
	{
		namespace StdC
		{
			namespace Internal
			{
				template <typename Dest, typename DestCharType, typename Source>
				struct Strlcpy2Class
				{
					static bool Strlcpy2Impl(Dest& d, const Source* pSource, size_t sourceLength)
					{
						const int requiredStrlen = EA::StdC::Strlcpy(&d[0], pSource, 0, sourceLength);

						if(requiredStrlen >= 0)
						{
							d.resize((typename Dest::size_type)requiredStrlen);
							EA::StdC::Strlcpy(&d[0], pSource, d.length() + 1, sourceLength);

							return true;
						}

						d.clear();
						return false;
					}
				};

				template <typename Dest, typename CharType> // Specialization for the case that source and dest are equal.
				struct Strlcpy2Class<Dest, CharType, CharType>
				{
					static bool Strlcpy2Impl(Dest& d, const CharType* pSource, size_t sourceLength)
						{ d.assign(pSource, sourceLength); return true; }
				};
			}

			template <typename Dest, typename Source>
			inline bool Strlcpy(Dest& d, const Source* pSource, size_t sourceLength = (size_t)~0)
			{
				if(sourceLength == (size_t)~0)
					sourceLength = Strlen(pSource);

				return Internal::Strlcpy2Class<Dest, typename Dest::value_type, Source>::Strlcpy2Impl(d, pSource, sourceLength);
			}
		}
	}
#endif

namespace EA
{

namespace IO
{

////////////////////////////////////////////////////////////////////////////
// gpTempDirectory
//
// Temporary directory that the user can specify to take precedence over 
// a system default temp directory. The user can use the GetTempDirectory
// and SetTempDirectory functions to get and set this value.
//
const uint32_t kTempDirectoryLength             = kMaxDirectoryLength + 1;
char16_t gpTempDirectory[kTempDirectoryLength]  = { 0 };

////////////////////////////////////////////////////////////////////////////
// gpCurrentWorkingDirectory
//
// This holds the current working directory. On platforms whereby the system
// supports the concept of current working directory, this value is not defined.
// On platforms whereby the the system does not support the concept of a 
// current working directory, this value is defined. The user can use 
// GetCurrentWorkingDirectory and SetCurrentWorkingDirectory to get and set
// this value.
//
// Note: A weakness of this variable is that system file io code is not aware
// of it and cannot use it. It can only be of use if the user intervenes and 
// reads this value before calling system file io functions.
//
	// Define nothing, as the system supports this.

////////////////////////////////////////////////////////////////////////////
// Sony functionality
//

#if EA_WCHAR_UNIQUE
#endif

////////////////////////////////////////////////////////////////////////////
// DriveInfo32::DriveInfo32
//
DriveInfo32::DriveInfo32(const char32_t* pName, DriveType driveType)
	: mType(driveType)
{
	if(pName)
		mName.assign(pName);
}

////////////////////////////////////////////////////////////////////////////
// DriveInfo16::DriveInfo16
//
DriveInfo16::DriveInfo16(const char16_t* pName, DriveType driveType)
	: mType(driveType)
{
	if(pName)
		mName.assign(pName);
}

////////////////////////////////////////////////////////////////////////////
// DriveInfo8::DriveInfo8
//
DriveInfo8::DriveInfo8(const char* pName, DriveType driveType)
	: mType(driveType)
{
	if(pName)
		mName.assign(pName);
}

////////////////////////////////////////////////////////////////////////////
// DriveInfoW::DriveInfoW
//
DriveInfoW::DriveInfoW(const wchar_t* pName, DriveType driveType)
	: mType(driveType)
{
	if(pName)
		mName.assign(pName);
}

////////////////////////////////////////////////////////////////////////////
// File::Create
//
EAIO_API bool File::Create(const char32_t* pPath, bool bTruncate)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::Create(path8.c_str(), bTruncate);
}

////////////////////////////////////////////////////////////////////////////
// File::Create
//
EAIO_API bool File::Create(const char16_t* pPath, bool bTruncate)
{
	if(!pPath || !(*pPath))
		return false;

		char path8[kMaxPathLength];
		size_t n = EA::StdC::Strlcpy(path8, pPath, kMaxPathLength);

		if(n < (size_t)kMaxPathLength)
		{
			// We have a problem here if the given file exists and is open by another 
			// entity but in write mode with no ability for us to read the file.
			const int fileHandle = open(path8, O_RDWR | O_CREAT | (bTruncate ? O_TRUNC : 0), 0777);

			if(fileHandle >= 0)
			{
				close(fileHandle);
				return true;
			}
		}

		return false;

}

EAIO_API bool File::Create(const char* pPath, bool bTruncate)
{
		if(pPath && pPath[0])
		{
			// We have a problem here if the given file exists and is open by another 
			// entity but in write mode with no ability for us to read the file.

			const int fileHandle = open(pPath, O_RDWR | O_CREAT | (bTruncate ? O_TRUNC : 0), 0777);

			if(fileHandle >= 0)
			{
				close(fileHandle);
				return true;
			}
		}

		return false;

}

////////////////////////////////////////////////////////////////////////////
// File::Exists
//
EAIO_API bool File::Exists(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::Exists(path8.c_str());
}

EAIO_API bool File::Exists(const char16_t* pPath)
{
	if(pPath && *pPath)
	{
		char path8[kMaxPathLength];
		size_t n = EA::StdC::Strlcpy(path8, pPath, kMaxPathLength);

		if(n < (size_t)kMaxPathLength)
		{
			if(strstr(path8, APPBUNDLE_PATH_PREFIX) == path8) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
			{
				AutoJNIEnv autoEnv;
				const bool result = AssetManagerJNI::Exists(autoEnv, path8 + APPBUNDLE_PATH_PREFIX_LENGTH);
				return result;
			}

			struct stat tempStat;
			const int result = stat(path8, &tempStat);

			if(result == 0)
			{
				if(S_ISREG(tempStat.st_mode))
					return true;
			}
		}
	}

	return false;
}

EAIO_API bool File::Exists(const char* pPath)
{
	if(pPath && pPath[0])
	{
		if(strstr(pPath, APPBUNDLE_PATH_PREFIX) == pPath) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
		{
			AutoJNIEnv autoEnv;
			const bool result = AssetManagerJNI::Exists(autoEnv, pPath + APPBUNDLE_PATH_PREFIX_LENGTH);
			return result;
		}

		struct stat tempStat;
		const int result = stat(pPath, &tempStat);

		if(result == 0)
		{
			if(S_ISREG(tempStat.st_mode))
				return true;
		}
	}

	return false;
}

namespace
{
	// This function uses wchar_t instead of char16_t and char32_t because the DirectoryIterator
	// class is currently defined in terms of wchar_t, and we use it below.
	bool PatternExistsW(const wchar_t* pPathPattern)
	{
		using namespace Path;

		// The EntryFindFirst function requires a valid directory path.
		// We must split pPathPattern into a directory and file component.
		const wchar_t* const pFileNamePattern = Path::GetFileName(pPathPattern);
		PathStringW directoryW(pPathPattern, pFileNamePattern);

		EntryFindData entryFindData;
		EntryFindData* const pEntryFindData = EntryFindFirst(directoryW.c_str(), pFileNamePattern, &entryFindData);

		if(pEntryFindData)
			EntryFindFinish(pEntryFindData);

		return (pEntryFindData != NULL);
	}
}

////////////////////////////////////////////////////////////////////////////
// File::PatternExists
//
EAIO_API bool File::PatternExists(const char32_t* pPathPattern)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 4) // if wchar_t == char32_t
		return PatternExistsW(pPathPattern);
	#else
		EA::IO::Path::PathStringW patternW;
		ConvertPath(patternW, pPathPattern);

		return PatternExistsW(patternW.c_str());
	#endif
}

EAIO_API bool File::PatternExists(const char16_t* pPathPattern)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 2) // if wchar_t == char16_t
		return PatternExistsW(pPathPattern);
	#else
		EA::IO::Path::PathStringW patternW;
		ConvertPath(patternW, pPathPattern);

		return PatternExistsW(patternW.c_str());
	#endif
}

EAIO_API bool File::PatternExists(const char* pPathPattern)
{
	// We have a limitation here: The input file pattern has to be UTF8, even on 
	// platforms that don't have explicitly UTF8 file systems (e.g. Unix). This limitation
	// exists because currently our EntryFindFirst/EntryFindNext functionality is wchar_t only.

	#if(EA_WCHAR_SIZE == 1) // if wchar_t == char
		return PatternExistsW(pPathPattern);
	#else
		EA::IO::Path::PathStringW patternW;
		ConvertPath(patternW, pPathPattern);

		return PatternExistsW(patternW.c_str());
	#endif
}

////////////////////////////////////////////////////////////////////////////
// File::IsWritable
//
// Todo: Complete this function properly. The current implementation
//       of reading the attribute isn't enough for a rigorous test.

EAIO_API bool File::IsWritable(const char32_t* pPath)
{
	return (GetAttributes(pPath) & kAttributeWritable) != 0;
}

EAIO_API bool File::IsWritable(const char16_t* pPath)
{
	return (GetAttributes(pPath) & kAttributeWritable) != 0;
}

EAIO_API bool File::IsWritable(const char* pPath)
{
	return (GetAttributes(pPath) & kAttributeWritable) != 0;
}

////////////////////////////////////////////////////////////////////////////
// File::Remove
//
EAIO_API bool File::Remove(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::Remove(path8.c_str());
}

////////////////////////////////////////////////////////////////////////////
// File::Remove
//
EAIO_API bool File::Remove(const char16_t* pPath)
{
	if(!pPath || !(*pPath))
		return false;

		char path8[kMaxPathLength];
		EA::StdC::Strlcpy(path8, pPath, kMaxPathLength);

		const int result = unlink(path8);
		return (result == 0);

}

EAIO_API bool File::Remove(const char* pPath)
{
		if(pPath && pPath[0])
		{
			const int result = unlink(pPath);
			return (result == 0);
		}

		return false;

}

////////////////////////////////////////////////////////////////////////////
// File::Move
//
EAIO_API bool File::Move(const char32_t* pPathSource, const char32_t* pPathDestination, bool bOverwriteIfPresent)
{
	Path::PathString8 pathSource8, pathDest8;
	ConvertPath(pathSource8, pPathSource);
	ConvertPath(pathDest8, pPathDestination);

	return File::Move(pathSource8.c_str(), pathDest8.c_str(), bOverwriteIfPresent);
}

EAIO_API bool File::Move(const char16_t* pPathSource, const char16_t* pPathDestination, bool bOverwriteIfPresent)
{
	if(!pPathSource || !*pPathSource || !pPathDestination || !*pPathDestination)
		return false;
	char pPathSource8[kMaxPathLength];
	char pPathDestination8[kMaxPathLength];
	StdC::Strlcpy(pPathSource8, pPathSource, kMaxPathLength);
	StdC::Strlcpy(pPathDestination8, pPathDestination, kMaxPathLength);

	if(!bOverwriteIfPresent && Exists(pPathDestination8))
		return false;
	if(rename(pPathSource8, pPathDestination8) == 0)
		return true;
	if(Copy(pPathSource, pPathDestination, bOverwriteIfPresent))
	{
		Remove(pPathSource);
		return true;
	}
	return false;
}

EAIO_API bool File::Move(const char* pPathSource, const char* pPathDestination, bool bOverwriteIfPresent)
{
		if(!bOverwriteIfPresent && Exists(pPathDestination))
			return false;
		
		// The NX has a non-standard rename implementation so we must use the nn version
			if(rename(pPathSource, pPathDestination) == 0)
				return true;

		// If we failed, it might be because we tried to move between two different filesystems.
		// In which case we must manually copy.
		if(Copy(pPathSource, pPathDestination, bOverwriteIfPresent))
		{
			Remove(pPathSource); // To consider: Back out of the copy if the remove fails.
			return true;
		}

		return false;

}

////////////////////////////////////////////////////////////////////////////
// File::Copy
//
EAIO_API bool File::Copy(const char32_t* pPathSource, const char32_t* pPathDestination, bool bOverwriteIfPresent)
{
	Path::PathString8 pathSource8, pathDest8;
	ConvertPath(pathSource8, pPathSource);
	ConvertPath(pathDest8, pPathDestination);

	return File::Copy(pathSource8.c_str(), pathDest8.c_str(), bOverwriteIfPresent);
}

///////////////////////////////////////////////////////////////////////////////
// File::Copy
//
EAIO_API bool File::Copy(const char16_t* pPathSource, const char16_t* pPathDestination, bool bOverwriteIfPresent)
{
	if(!(bOverwriteIfPresent || !Exists(pPathDestination)))
		return false;

	EA::IO::FileStream srcStream(pPathSource);
	bool result = srcStream.Open(EA::IO::kAccessFlagRead, kCDOpenExisting, EA::IO::FileStream::kShareRead, EA::IO::FileStream::kUsageHintNone);

	if(!result)
		return false;

	EA::IO::FileStream dstStream(pPathDestination);
	result = dstStream.Open(EA::IO::kAccessFlagWrite, kCDCreateAlways, EA::IO::FileStream::kShareWrite, EA::IO::FileStream::kUsageHintNone);

	if(!result)
	{
		srcStream.Close();
		return false;
	}

	const uint64_t kBufferSize(1024);
	char           pBuffer[kBufferSize];
	size_type      readCount = 0;

	do
	{
		readCount = srcStream.Read(pBuffer, kBufferSize);

		if(readCount > 0)
		{    
			size_type writeCount      = 0;
			size_type writtenCount    = 0;
			off_type previousPosition = dstStream.GetPosition(kPositionTypeBegin);

			do 
			{
				result = dstStream.Write(pBuffer + writeCount, readCount - writeCount);
				writtenCount = dstStream.GetPosition(kPositionTypeBegin) - previousPosition;
			} while((result) && ((writeCount += writtenCount) < readCount));
		}
	}while((result) && (readCount > 0));

	dstStream.Close();

	return result;
}

EAIO_API bool File::Copy(const char* pPathSource, const char* pPathDestination, bool bOverwriteIfPresent)
{
		bool bResult = false;

		if(bOverwriteIfPresent || !Exists(pPathDestination))
		{
			EA::IO::FileStream fileSource(pPathSource);

			if(fileSource.Open(kAccessFlagRead))
			{
				EA::IO::FileStream fileDest(pPathDestination);

				if(fileDest.Open(kAccessFlagReadWrite, kCDCreateAlways))
				{
					const size_type kBufferSize(2048);
					char            pBuffer[kBufferSize];
					size_type       readCount = 0;

					bResult = true; // True until proven false below.

					do {
						readCount = fileSource.Read(pBuffer, kBufferSize);

						if(readCount == kSizeTypeError)
							bResult = false;
						else if(readCount > 0)
							bResult = fileDest.Write(pBuffer, readCount);
					} while (bResult && (readCount > 0)); // While no error and while we aren't done yet.
				}
			}
		}

		return bResult;
}

////////////////////////////////////////////////////////////////////////////
// File::Stat
//
EAIO_API bool File::Stat(const char32_t* pPath, StatData& statData)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::Stat(path8.c_str(), statData);
}

EAIO_API bool File::Stat(const char16_t* pPath, StatData& statData)
{
	// For Windows and some other supporting Microsoft platforms we need to use wchar_t paths.
		Path::PathString8 path8;
		ConvertPath(path8, pPath);
		return File::Stat(path8.c_str(), statData);
}

EAIO_API bool File::Stat(const char* pPath, StatData& statData)
{
	if(strstr(pPath, APPBUNDLE_PATH_PREFIX) == pPath) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
	{
		AutoJNIEnv autoEnv;
		const bool result = AssetManagerJNI::Exists(autoEnv, pPath + APPBUNDLE_PATH_PREFIX_LENGTH);
		return result;
	}

	struct stat tempStat;
	const int result = stat(pPath, &tempStat);

	if(result == 0)
	{
		statData.mFlags            = kStatFlagAll;
		statData.mCreationTime     = (time_t)tempStat.st_ctime;
		statData.mModificationTime = (time_t)tempStat.st_mtime;
		statData.mAccessTime       = (time_t)tempStat.st_atime;
		statData.mSize             = (uint64_t)tempStat.st_size;
		return true;
	}

	statData.mFlags = 0;
	return false;
}

////////////////////////////////////////////////////////////////////////////
// File::GetSize
//
EAIO_API size_type File::GetSize(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::GetSize(path8.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// File::GetSize
//
// Returns the file size in bytes.
//
EAIO_API size_type File::GetSize(const char16_t* pPath)
{
	size_type nReturnValue = kSizeTypeError;

		Path::PathString8 path8;
		ConvertPath(path8, pPath);

		return File::GetSize(path8.c_str());
			

	return nReturnValue;
}

EAIO_API size_type File::GetSize(const char* pPath)
{
		#if defined(EA_HAVE_SYS_STAT_H) 
			// Some platforms (especially mobile) provide an alternative read-only file system
			// embedded within the executable application/package. We have standardized on the 
			// convention that paths to this file system are prefixed with "appbundle:/"
			#if defined(APPBUNDLE_PATH_PREFIX)
				if(strstr(pPath, APPBUNDLE_PATH_PREFIX) == pPath) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
				{
					FileStream fileStream(pPath);

					if(fileStream.Open(kAccessFlagRead))
						return fileStream.GetSize();
					return kSizeTypeError;
				}
			#endif

			struct stat tempStat;
			const int result = stat(pPath, &tempStat);
			if(result == 0)
				return (size_type)tempStat.st_size;
			return kSizeTypeError;
		#else
			return kSizeTypeError;
		#endif
}

////////////////////////////////////////////////////////////////////////////
// File::GetAttributes
//
EAIO_API int File::GetAttributes(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::GetAttributes(path8.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// File::GetAttributes
//
EAIO_API int File::GetAttributes(const char16_t* pPath)
{
	int nAttributes = 0;

		if(pPath)
		{
			Path::PathString8 path8;
			ConvertPath(path8, pPath);

			return File::GetAttributes(path8.c_str());
		}

	return nAttributes;
}

EAIO_API int File::GetAttributes(const char* pPath)
{
		#if defined(EA_HAVE_SYS_STAT_H)
			int nAttributes = 0;

			// Some platforms (especially mobile) provide an alternative read-only file system
			// embedded within the executable application/package. We have standardized on the 
			// convention that paths to this file system are prefixed with "appbundle:/"
			#if defined(APPBUNDLE_PATH_PREFIX)
				if(strstr(pPath, APPBUNDLE_PATH_PREFIX) == pPath) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
				{
					nAttributes |= kAttributeReadable;

					if(Directory::Exists(pPath))
						nAttributes |= kAttributeDirectory;

					return nAttributes;
				}
			#endif

			struct stat tempStat;
			const int result = stat(pPath, &tempStat);
			if(result == 0)
			{
				if(tempStat.st_mode & S_IRUSR)
					nAttributes |= kAttributeReadable;
				if(tempStat.st_mode & S_IWUSR)
					nAttributes |= kAttributeWritable;
				if(tempStat.st_mode & S_IXUSR)
					nAttributes |= kAttributeExecutable;

				if((tempStat.st_mode & S_IFDIR) == S_IFDIR)
					nAttributes |= kAttributeDirectory;
				if((tempStat.st_mode & S_IFLNK) == S_IFLNK)
					nAttributes |= kAttributeAlias;
			}

			return nAttributes;
		#else
			return 0;
		#endif
}

////////////////////////////////////////////////////////////////////////////
// File::SetAttributes
//
EAIO_API bool File::SetAttributes(const char32_t* pPath, int nAttributeMask, bool bEnable)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::SetAttributes(path8.c_str(), nAttributeMask, bEnable);
}

///////////////////////////////////////////////////////////////////////////////
// File::SetAttributes
//
EAIO_API bool File::SetAttributes(const char16_t* pPath, int nAttributeMask, bool bEnable)
{
	if(!pPath || !pPath[0])
		return false;

		Path::PathString8 path8;
		ConvertPath(path8, pPath);

		return File::SetAttributes(path8.c_str(), nAttributeMask, bEnable);

}

EAIO_API bool File::SetAttributes(const char* pPath, int nAttributeMask, bool bEnable)
{
	if(pPath && pPath[0]) // Some Unixes (e.g. OSX) stat will return 0 (success) on an empty path, so we add this check.
	{
		struct stat tempStat;
		if (stat(pPath, &tempStat) == 0) // The game build returns false when stat succeeds.
			return false;

		mode_t modeChange = 0;

		if (nAttributeMask & kAttributeReadable)
			modeChange |= S_IRUSR;
		if (nAttributeMask & kAttributeWritable)
			modeChange |= S_IWUSR;
		if (nAttributeMask & kAttributeExecutable)
			modeChange |= S_IXUSR;

		if (modeChange == 0)
			return true;

		mode_t newMode;
		if (bEnable)
			newMode = tempStat.st_mode | modeChange;
		else
			newMode = tempStat.st_mode & ~modeChange;

		if (chmod(pPath, newMode) == 0)
			return true;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////
// File::GetTime
//
EAIO_API time_t File::GetTime(const char32_t* pPath, FileTimeType timeType)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::GetTime(path8.c_str(), timeType);
}

///////////////////////////////////////////////////////////////////////////////
// File::GetTime
//
// Microsoft provides a stat/_wstat function for getting the time of a file, 
// but their implementation is non-conforming. In particular the Microsoft stat 
// function implementations convert file time to local time:
//      http://support.microsoft.com/kb/190315.
// Unix-based stat usage is OK, as Unix stat doesn't adjust time values and 
// instead uses UTC values without modification.
//
EAIO_API time_t File::GetTime(const char16_t* pPath, FileTimeType timeType)
{

		Path::PathString8 path8;
		ConvertPath(path8, pPath);
		return File::GetTime(path8.c_str(), timeType);

}

EAIO_API time_t File::GetTime(const char* pPath, FileTimeType timeType)
{
	if(strstr(pPath, APPBUNDLE_PATH_PREFIX) == pPath) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
	{
		AutoJNIEnv autoEnv;
		bool result = AssetManagerJNI::Exists(autoEnv, pPath + APPBUNDLE_PATH_PREFIX_LENGTH);

		return (result ? 1319738365 : 0);  // 1319738365 is October 27, 2011. To do: Have this return the application executable time.
	}

	struct stat tempStat;
	const int result = stat(pPath, &tempStat);

	if(result == 0)
	{
		if(timeType == kFileTimeTypeCreation)
			return tempStat.st_ctime;
		else if(timeType == kFileTimeTypeLastModification)
			return tempStat.st_mtime;
		else if(timeType == kFileTimeTypeLastAccess)
			return tempStat.st_atime;
	}

	return 0;
}

////////////////////////////////////////////////////////////////////////////
// File::SetTime
//
EAIO_API bool File::SetTime(const char32_t* pPath, int nFileTimeTypeFlags, time_t nTime)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return File::SetTime(path8.c_str(), nFileTimeTypeFlags, nTime);
}

///////////////////////////////////////////////////////////////////////////////
// File::SetTime
//
EAIO_API bool File::SetTime(const char16_t* pPath, int nFileTimeTypeFlags, time_t nTime)
{
	using namespace EA::IO::Path;

			 utimbuf timbuf;
	
		// Not supported by most platforms:
		//if(nFileTimeTypeFlags & kFileTimeTypeCreation)
		//    timbuf.modtime = nTime;
		//else
		//    timbuf.modtime = GetFileTime(pPath, kFileTimeTypeCreation);

		if(nFileTimeTypeFlags & kFileTimeTypeLastModification)
			timbuf.modtime = nTime;
		else
			timbuf.modtime = File::GetTime(pPath, kFileTimeTypeLastModification);
		if(nFileTimeTypeFlags & kFileTimeTypeLastAccess)
			timbuf.actime  = nTime;
		else
			timbuf.actime = File::GetTime(pPath, kFileTimeTypeLastAccess);

		//We convert here and not above to avoid the extra conversion 
		//calls associated with 8 bit chars in FileUtil
		PathString8 path8;
		ConvertPath(path8, pPath);

			return (utime(path8.c_str(), &timbuf) == 0);

}

EAIO_API bool File::SetTime(const char* pPath, int nFileTimeTypeFlags, time_t nTime)
{
		utimbuf timbuf;
	
		if(nFileTimeTypeFlags & kFileTimeTypeLastModification)
			timbuf.modtime = nTime;
		else
			timbuf.modtime = File::GetTime(pPath, kFileTimeTypeLastModification);
		if(nFileTimeTypeFlags & kFileTimeTypeLastAccess)
			timbuf.actime  = nTime;
		else
			timbuf.actime = File::GetTime(pPath, kFileTimeTypeLastAccess);

		return (utime(pPath, &timbuf) == 0);
}

////////////////////////////////////////////////////////////////////////////
// File::ResolveAlias
//
EAIO_API File::ResolveAliasResult File::ResolveAlias(const char32_t* pPathSource, char32_t* pPathDestination, 
													 uint32_t nDestPathCapacity)
{
	Path::PathString16 pathSource16;
	ConvertPath(pathSource16, pPathSource);

	char16_t pPathDest16[EA::IO::kMaxPathLength];

	File::ResolveAliasResult result = File::ResolveAlias(pathSource16.c_str(), pPathDest16, EA::IO::kMaxPathLength);
	EA::StdC::Strlcpy(pPathDestination, pPathDest16, nDestPathCapacity, EA::StdC::Strlen(pPathDest16));

	return result;
}

///////////////////////////////////////////////////////////////////////////////
// File::ResolveAlias
//
EAIO_API File::ResolveAliasResult File::ResolveAlias(const char16_t* pPathSource, char16_t* pPathDestination, 
													 uint32_t nDestPathCapacity)
{
	ResolveAliasResult result = kRARInvalid;

	if(File::Exists(pPathSource))
	{
		result = kRARNone;

	}

	if(result != kRARAlias) // If an alias was not found... copy the source to the dest.
	{
		if(pPathDestination && (pPathSource != pPathDestination)) // If the user provided a dest and it wasn't the same memory as the source...
			EA::StdC::Strlcpy(pPathDestination, pPathSource, nDestPathCapacity);
	}
	
	return result;
}

////////////////////////////////////////////////////////////////////////////
// File::CreateAlias
//
EAIO_API bool File::CreateAlias(const char32_t* pDestinationPath, const char32_t* pShortcutPath, 
								const char32_t* pShortcutDescription, const char32_t* pShortcutArguments)
{
	Path::PathString8 pathDest8, pathShortcut8, pathDescription8, pathArgs8;
	ConvertPath(pathDest8,        pDestinationPath);
	ConvertPath(pathShortcut8,    pShortcutPath);
	ConvertPath(pathDescription8, pShortcutDescription);
	ConvertPath(pathArgs8,        pShortcutArguments);

	return File::CreateAlias(pathDest8.c_str(), pathShortcut8.c_str(), pathDescription8.c_str(), pathArgs8.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// File::CreateAlias
//
EAIO_API bool File::CreateAlias(const char16_t* pDestinationPath, const char16_t* pShortcutPath, 
								const char16_t* pShortcutDescription, const char16_t* pShortcutArguments)
{
	using namespace EA::IO::Path;

	if(pDestinationPath[0])
	{
			EA_UNUSED(pDestinationPath);
			EA_UNUSED(pShortcutPath);
			EA_UNUSED(pShortcutDescription);
			EA_UNUSED(pShortcutArguments);
	}

	return false;
}

EAIO_API bool File::CreateAlias(const char* pDestinationPath,
								const char* pShortcutPath, 
								const char* pShortcutDescription,
								const char* pShortcutArguments)
{
	// This function currently doesn't have a pathway for non-UTF8 char strings.
	// As it currently stands, that doesn't matter much because the implementation
	// currently is implemented only for Windows, with which we require all file 
	// paths to be Unicode.

	using namespace EA::IO::Path;

	PathString16 pathDest16;
	PathString16 pathShortcut16;
	PathString16 shortcutDescription16;
	PathString16 shortcutArguments16;

	ConvertPath(pathDest16,            pDestinationPath);
	ConvertPath(pathShortcut16,        pShortcutPath);
	ConvertPath(shortcutDescription16, pShortcutDescription);
	ConvertPath(shortcutArguments16,   pShortcutArguments);

	return File::CreateAlias(pathDest16.c_str(),
							 pathShortcut16.c_str(), 
							 shortcutDescription16.c_str(),
							 shortcutArguments16.c_str());
}

////////////////////////////////////////////////////////////////////////////
// File::IsVolumeAvailable
//
EAIO_API bool IsVolumeAvailable(const char32_t* pPath, int timeoutMS)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return IsVolumeAvailable(path8.c_str(), timeoutMS);
}

EAIO_API bool IsVolumeAvailable(const char16_t* pPath, int timeoutMS)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return IsVolumeAvailable(path8.c_str(), timeoutMS);
}

EAIO_API bool IsVolumeAvailable(const char* pPath, int timeoutMS)
{
	// Complete this for other platforms as required.
	EA_UNUSED(pPath); EA_UNUSED(timeoutMS);
	return true;
}

///////////////////////////////////////////////////////////////////////////////
// InitializeFileSystem
//
EAIO_API bool InitializeFileSystem(bool)
{
	return true;
}

///////////////////////////////////////////////////////////////////////////////
// MakeTempPathName
//
EAIO_API bool MakeTempPathName(char32_t* pPath, const char32_t* pDirectory, const char32_t* pFileName, const char32_t* pExtension, uint32_t nDestPathCapacity)
{
	char path8[kMaxPathLength];      path8[0] = 0;
	char directory8[kMaxPathLength]; directory8[0] = 0;
	char fileName8[kMaxPathLength];  fileName8[0] = 0;
	char extension8[kMaxPathLength]; extension8[0] = 0;

	if(pDirectory)
		EA::StdC::Strlcpy(directory8, pDirectory, kMaxPathLength);
	if(pFileName)
		EA::StdC::Strlcpy(fileName8, pFileName, kMaxPathLength);
	if(pExtension)
		EA::StdC::Strlcpy(extension8, pExtension, kMaxPathLength);

	bool result = MakeTempPathName(path8, pDirectory ? directory8 : NULL, 
										  pFileName  ? fileName8  : NULL, 
										  pExtension ? extension8 : NULL, 
								   kMaxPathLength);

	if(result) // If succeeded...
	{
		int strlcpyResult = EA::StdC::Strlcpy(pPath, path8, nDestPathCapacity); // Copy to the user-supplied path.

		if((strlcpyResult > 0) && (strlcpyResult < (int)nDestPathCapacity)) // If there wasn't an error and if there was enough space...
			return true;
	}

	return false;
}

EAIO_API bool MakeTempPathName(char16_t* pPath, const char16_t* pDirectory, const char16_t* pFileName, const char16_t* pExtension, uint32_t nDestPathCapacity)
{
	#if EAIO_MKSTEMPS_AVAILABLE
		// We do character arrays instead of string literals because string literals won't be possible if wchar_t != char16_t.
		const char16_t tmp[]    = { '/', 't', 'm', 'p', '/', 0 };
		const char16_t temp[]   = { 't', 'm', 'p', 0 };
		const char16_t XXXXXX[] = { 'X', 'X', 'X', 'X', 'X', 'X', 0}; // Some mkstemps implementations (e.g. Linux) require that there be six Xs and no less, while others don't (BSD).
		const char16_t empty[]  = { 0 };

		if(!pDirectory)
			pDirectory = tmp;

		if(!pFileName)
			pFileName = temp;
		
		if(!pExtension)
			pExtension = empty;
		
		char path8[kMaxPathLength];

		size_t  nLength = EA::StdC::Strlcpy(path8,           pDirectory,         kMaxPathLength,           EA::StdC::Strlen(pDirectory));
		nLength +=        EA::StdC::Strlcpy(path8 + nLength, pFileName,          kMaxPathLength - nLength, EA::StdC::Strlen(pFileName));
		nLength +=        EA::StdC::Strlcpy(path8 + nLength, XXXXXX,             kMaxPathLength - nLength, EA::StdC::Strlen(XXXXXX));
		nLength +=        EA::StdC::Strlcpy(path8 + nLength, pExtension,         kMaxPathLength - nLength, EA::StdC::Strlen(pExtension));
		
		// We have a path8 like so: /UserSpecifiedDirectory/UserSpecifiedFileNameXXXXXX.userSpecfiedExtension
		int fd = mkstemps(path8, (int)EA::StdC::Strlen(pExtension));
		if(fd == -1)
			return false;
		close(fd);
		
		EA::StdC::Strlcpy(pPath, path8, nDestPathCapacity);
		return true;

	#else

		using namespace EA::IO::Path;
		char path8[kMaxPathLength];
		char directory8[kMaxPathLength];
		char fileName8[kMaxPathLength];
		char extension8[kMaxPathLength];
		char *pFileName8 = NULL, *pDirectory8 = NULL, *pExtension8 = NULL;

		if (pDirectory != NULL)
		{
			EA::StdC::Strlcpy(directory8, pDirectory, sizeof directory8);
			pDirectory8 = directory8;
		}

		if (pFileName != NULL)
		{
			EA::StdC::Strlcpy(fileName8, pFileName, sizeof fileName8);
			pFileName8 = fileName8;
		}

		if (pExtension != NULL)
		{
			EA::StdC::Strlcpy(extension8, pExtension, sizeof extension8);
			pExtension8 = extension8;
		}

		bool result = MakeTempPathName(path8, pDirectory8, pFileName8, pExtension8, kMaxPathLength);
		if (result)
		{
			const int requiredLength = EA::StdC::Strlcpy(pPath, path8, nDestPathCapacity);
			if ((requiredLength < 0) || requiredLength > static_cast<int>(nDestPathCapacity))
				result = false;
		}

		return result;

	#endif
}

EAIO_API bool MakeTempPathName(char* pPath, const char* pDirectory, const char* pFileName, const char* pExtension, uint32_t nDestPathCapacity)
{
	if(pPath)
	{
		static const char pFileNameDefault[]  = { 't', 'e', 'm', 'p', 0 };
		static const char pExtensionDefault[] = { '.', 't', 'm', 'p', 0 };

		const uint32_t nTime = (uint32_t)EAIOTime();
		uint32_t       nRand = EAIORand();
		char        tempPath[kMaxPathLength];

		if(!pFileName)
			pFileName = pFileNameDefault;

		if(!pExtension)
			pExtension = pExtensionDefault;

		if(!pDirectory)
		{
			if(!GetTempDirectory(tempPath))
				return false;
			pDirectory = tempPath;
		}

		for(size_t i = 0; i < 100000; i++, nRand = EAIORand())
		{
			char buffer[20];

			Path::PathString8 tempFilePath(pDirectory);
			Path::Append(tempFilePath, pFileName);

			tempFilePath.operator+=(EA::StdC::U32toa(nTime ^ nRand, buffer, 10));
			tempFilePath.operator+=(pExtension);

			uint32_t nSrcPathLength = (uint32_t)tempFilePath.length();
			if(nSrcPathLength > nDestPathCapacity)
				break;

			EA::StdC::Strlcpy(pPath, tempFilePath.c_str(), nDestPathCapacity);

			FileStream fileStream(pPath);
			if(fileStream.Open(kAccessFlagReadWrite, kCDCreateNew))
			{
				fileStream.Close();
				return true;
			}
			else if(fileStream.GetState() == kFSErrorWriteProtect) // If the directory cannot be written to...
				break;
		}
	}

	return false;
}

EAIO_API int GetTempDirectory(char32_t* pDirectory, uint32_t nPathCapacity)
{
	char pPathDest8[EA::IO::kMaxPathLength];

	int length = GetTempDirectory(pPathDest8, EA::IO::kMaxPathLength);

	if(length >= 0)
	{
		int newLength = EA::StdC::Strlcpy(pDirectory, pPathDest8, nPathCapacity, (size_t)length);
			
		if(newLength < (int)nPathCapacity)
			length = newLength;
		else
			length = -1;
	}

	return length;
}

///////////////////////////////////////////////////////////////////////////////
// GetTempDirectory
//
EAIO_API int GetTempDirectory(char16_t* pDirectory, uint32_t nPathCapacity)
{
	// Check to see if the user manually specified a temp directory.
	if(gpTempDirectory[0])
	{
		// To do: Call Directory::EnsureExists and check its return value.
		EA::StdC::Strlcpy(pDirectory, gpTempDirectory, nPathCapacity);
		return (int)EA::StdC::Strlen(pDirectory);
	}

	char directory8[kMaxDirectoryLength];
	int result = GetTempDirectory(directory8, kMaxDirectoryLength);
	if (result >= 0)
	{
		const int requiredLength = EA::StdC::Strlcpy(pDirectory, directory8, nPathCapacity);
		if ((requiredLength < 0) || (requiredLength > static_cast<int>(nPathCapacity)))
			result = -1;
	}

	return result;
}

EAIO_API int GetTempDirectory(char* pDirectory, uint32_t nPathCapacity)
{
	// Check to see if the user manually specified a temp directory.
	if(gpTempDirectory[0])
	{
		// To do: Call Directory::EnsureExists and check its return value.
		return (int)(unsigned)EA::StdC::Strlcpy(pDirectory, gpTempDirectory, nPathCapacity);
	}

		size_t nLength = EA::StdC::Strlen(AssetManagerJNI::GetTempRoot());
		EA::StdC::Strlcpy(pDirectory, AssetManagerJNI::GetTempRoot(), nPathCapacity);
		Path::EnsureTrailingSeparator(pDirectory, nPathCapacity);
		return nLength;

}

////////////////////////////////////////////////////////////////////////////
// File::SetTempDirectory
//
EAIO_API bool SetTempDirectory(const char32_t* pDirectory)
{
	Path::PathString8 path8;
	ConvertPath(path8, pDirectory);
	return SetTempDirectory(path8.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// SetTempDirectory
//
EAIO_API bool SetTempDirectory(const char16_t* pDirectory)
{
	using namespace EA::IO::Path;

	const size_t nDirectoryLength = EA::StdC::Strlen(pDirectory);

	// We use +2 because we need room for trailing nul char and for a possible appending
	// of a path separator. Strictly speaking, we should make the code a little smarter
	// about the required length and the trailing path separator, but we are simple for now.
	if((nDirectoryLength + 2) <= kTempDirectoryLength)
	{
		if(pDirectory[0])
		{
			EA::StdC::Strlcpy(gpTempDirectory, pDirectory, kTempDirectoryLength);
			Path::EnsureTrailingSeparator(gpTempDirectory, kTempDirectoryLength);

			if(!Directory::Exists(gpTempDirectory))
				return Directory::Create(gpTempDirectory);
		}
		else
			gpTempDirectory[0] = 0;

		return true;
	}

	return false;
}

EAIO_API bool SetTempDirectory(const char* pDirectory)
{
	// This function currently requires UTF8 path strings.

	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pDirectory);

	return SetTempDirectory(path16.c_str());
}

////////////////////////////////////////////////////////////////////////////
// GetDriveFreeSpace
//
EAIO_API uint64_t GetDriveFreeSpace(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return GetDriveFreeSpace(path8.c_str());
}

#if EA_WCHAR_UNIQUE
EAIO_API uint64_t GetDriveFreeSpace(const wchar_t* pPath);
#endif

///////////////////////////////////////////////////////////////////////////////
// GetDriveFreeSpace
//
EAIO_API uint64_t GetDriveFreeSpace(const char16_t* pPath)
{
		char path8[kMaxPathLength];
		EA::StdC::Strlcpy(path8, pPath, kMaxPathLength);

		if(Directory::Exists(path8) || File::Exists(path8))
		{
			if(strstr(path8, APPBUNDLE_PATH_PREFIX) == path8) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
				return 0; // App bundles are read-only at runtime.
			else
			{
				struct statfs info;
				const int result = statfs(path8, &info);

				if(result == 0)
					return ((uint64_t)info.f_frsize * (uint64_t)info.f_bfree); // The data type of f_frsize and f_bfree may differ between Unix systems.
			}
		}
		// Else fall through and return an error.

	return UINT64_C(0xffffffffffffffff);
}

EAIO_API uint64_t GetDriveFreeSpace(const char* pPath)
{
	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pPath);

	return GetDriveFreeSpace(path16.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// GetDriveName
//
EAIO_API int GetDriveName(const char32_t* pPath, char32_t* pName)
{
	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pPath);
	
	char16_t driveName[EA::IO::kMaxVolumeNameLength];

	const int result = GetDriveName(path16.c_str(), driveName);

	if(result > 0)
		EA::StdC::Strlcpy(pName, driveName, kMaxVolumeNameLength);
	else
		pName[0] = 0;

	return result;
}

EAIO_API int GetDriveName(const char16_t* pPath, char16_t* pName)
{
	EA_ASSERT(*pPath); // Assert that the input is non-empty.

		int i;

		// Copy the first component of pPath into pName. Thus if pPath is /abc/def/ghi,
		// pName will be set to /abc (no trailing separator, as it is a volume name).
		for(i = 1, pName[0] = pPath[0]; pPath[i] != '/'; ++i)
			pName[i] = pPath[i];
		pName[i] = 0;

		return i;

}

EAIO_API int GetDriveName(const char* pPath, char* pName)
{
	// This function currently requires UTF8 path strings.

	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pPath);
	
	char16_t driveName[EA::IO::kMaxVolumeNameLength];

	const int result = GetDriveName(path16.c_str(), driveName);

	if(result > 0)
		EA::StdC::Strlcpy(pName, driveName, kMaxVolumeNameLength);
	else
		pName[0] = 0;

	return result;
}

///////////////////////////////////////////////////////////////////////////////
// GetDriveSerialNumber
//
EAIO_API int GetDriveSerialNumber(const char32_t* pPath, char32_t* pSerialNumber)
{
	char16_t path16[kMaxPathLength];
	char16_t serialNumber16[kMaxPathLength];
	EA::StdC::Strlcpy(path16, pPath, kMaxPathLength);
	int ret = GetDriveSerialNumber(path16, serialNumber16); 
	EA::StdC::Strlcpy(pSerialNumber, path16, kMaxPathLength);
	return ret;
}

///////////////////////////////////////////////////////////////////////////////
// GetDriveSerialNumber
//
EAIO_API int GetDriveSerialNumber(const char16_t* pPath, char16_t* pSerialNumber)
{
		// Bug Paul Pedriana for this if you need it.
		EA_UNUSED(pPath);
		pSerialNumber[0] = 0;
		return 0;
}

EAIO_API int GetDriveSerialNumber(const char* pPath, char* pSerialNumber)
{
	// This function currently requires UTF8 path strings.

	char16_t pPath16[kMaxPathLength];
	char16_t pSerialNumber16[kMaxVolumeSerialNumberLength];

	EA::StdC::Strlcpy(pPath16, pPath, kMaxPathLength);
	const int result = GetDriveSerialNumber(pPath16, pSerialNumber16);
	if(result > 0)
		EA::StdC::Strlcpy(pSerialNumber, pSerialNumber16, kMaxVolumeSerialNumberLength);
	else
		pSerialNumber[0] = 0;
	return result;
}

////////////////////////////////////////////////////////////////////////////
// GetDriveTypeValue
//
EAIO_API DriveType GetDriveTypeValue(const char32_t* pPath)
{
	Path::PathString8 path8;
	ConvertPath(path8, pPath);
	return GetDriveTypeValue(path8.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// GetDriveTypeValue
//
EAIO_API DriveType GetDriveTypeValue(const char16_t* pPath)
{
		EA_UNUSED(pPath); // Prevent possible compiler warnings related to disuse.
		return kDriveTypeFixed;

}

EAIO_API DriveType GetDriveTypeValue(const char* pPath)
{
	// This function currently requires UTF8 path strings.
	// To do: Flip the 16 and 8 bit versions so the 8 bit version does all the work.

	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pPath);

	return GetDriveTypeValue(path16.c_str());
}

///////////////////////////////////////////////////////////////////////////////
// GetDriveInfo
//
EAIO_API size_t GetDriveInfo(DriveInfo32* pDriveInfoArray, size_t nDriveInfoArrayCapacity)
{
	DriveInfo8 driveInfo8Array[10];
	size_t     count = GetDriveInfo(driveInfo8Array, EAArrayCount(driveInfo8Array));
	
	if(count > nDriveInfoArrayCapacity)
		count = nDriveInfoArrayCapacity;

	// Copy to user-supplied drive info, converting to char32_t while doing so.
	for(size_t i = 0; i < count; i++)
	{
		pDriveInfoArray[i].mType = driveInfo8Array[i].mType;
		EA::StdC::Strlcpy(pDriveInfoArray[i].mName, driveInfo8Array[i].mName);
	}

	return count;
}

EAIO_API size_t GetDriveInfo(DriveInfo8* pDriveInfoArray, size_t nDriveInfoArrayCapacity)
{

		// Bug Paul Pedriana to finish this for the given platform.
		EA_UNUSED(pDriveInfoArray); EA_UNUSED(nDriveInfoArrayCapacity);
		return 0;

}

///////////////////////////////////////////////////////////////////////////////
// Directory::Exists
//
EAIO_API bool Directory::Exists(const char32_t* pDirectory)
{
	Path::PathString8 path8;
	ConvertPath(path8, pDirectory);
	return Directory::Exists(path8.c_str());
}

EAIO_API bool Directory::Exists(const char16_t* pDirectory)
{
	if(pDirectory && *pDirectory)
	{
		char directory8[kMaxPathLength];
		size_t n = EA::StdC::Strlcpy(directory8, pDirectory, kMaxPathLength);

		if(n < (size_t)kMaxPathLength) // If the string could be fully copied...
		{
			if(strstr(directory8, APPBUNDLE_PATH_PREFIX) == directory8) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
			{
				DirectoryIterator            iterator;
				DirectoryIterator::EntryList entryList;                         // We don't do anything with this.
				Path::PathStringW            directoryW;

				ConvertPath(directoryW, pDirectory);

				Path::EnsureTrailingSeparator(directoryW);                                   // e.g. "/abc/def/"
				const wchar_t* pLeafDirectoryW = Path::FindComponentRvs(directoryW.c_str()); // e.g. "def/"
				Path::PathStringW leafDirectoryW(pLeafDirectoryW);
				directoryW.erase(const_cast<wchar_t*>(pLeafDirectoryW), directoryW.end());   // e.g. "/abc/"

				size_t entryCount = iterator.Read(directoryW.c_str(), entryList, leafDirectoryW.c_str(), kDirectoryEntryDirectory, 1); // e.g. look in directory "/abc/" for a directory entry named "def/"

				return (entryCount != 0);
			}
			else
			{
				struct stat tempStat;
				const int result = stat(directory8, &tempStat);

				if(result == 0)
					return S_ISDIR(tempStat.st_mode) != 0;
			}
		}
	}

	return false;
}

EAIO_API bool Directory::Exists(const char* pDirectory)
{
	if(pDirectory && *pDirectory)
	{
		struct stat tempStat;
		int result;

		if(strstr(pDirectory, APPBUNDLE_PATH_PREFIX) == pDirectory) // If the path begins with the APPBUNDLE_PATH_PREFIX prefix..
		{
			EA::IO::Path::PathString16 path16;
			ConvertPath(path16, pDirectory);

			return Directory::Exists(path16.c_str());
		}

		result = stat(pDirectory, &tempStat);

		if(result == 0)
			return S_ISDIR(tempStat.st_mode) != 0;

		result = stat(pDirectory, &tempStat);

		if(result == 0)
			return S_ISDIR(tempStat.st_mode) != 0;
	}

	return false;
}

///////////////////////////////////////////////////////////////////////////////
// Directory::EnsureExists
//
EAIO_API bool Directory::EnsureExists(const char32_t* pDirectory)
{
	if(pDirectory && *pDirectory)
	{
		if(Directory::Exists(pDirectory))
			return true;
		return Directory::Create(pDirectory);    
	}
	return false;
}

EAIO_API bool Directory::EnsureExists(const char16_t* pDirectory)
{
	if(pDirectory && *pDirectory)
	{
		if(Directory::Exists(pDirectory))
			return true;
		return Directory::Create(pDirectory);    
	}
	return false;
}

EAIO_API bool Directory::EnsureExists(const char* pDirectory)
{
	if(pDirectory && *pDirectory)
	{
		if(Directory::Exists(pDirectory))
			return true;
		return Directory::Create(pDirectory);    
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////
// Directory::Create
//
//  This function actually builds a path or file. Note that if the directory
//  didn't exist previously, this function makes it. This function leaves the
//  system as is if not able to create the entry. Thus, this function is not
//  the same as the C runtime 'mkdir' function or similar OS-supplied functions,
//  as they will only create a directory if the parent directory already exists.
//
//  Win32 example:
//      C:\blah1\blah2\blah3\        Directory
//      C:\blah1\                    Part1
//      C:\blah1\blah2\              Part2
//      C:\blah1\blah2\blah3\        Part3
//
//  Unix example:
//      /blah1/blah2/blah3/          Directory
//      /blah1/                      Part1
//      /blah1/blah2/                Part2
//      /blah1/blah2/blah3/          Part3
//
//  Win32 UNC Example:
//      \\SomeServer\SomeVolume\blah2\blah3\     // Win32
//
namespace
{
	bool CreateDirectoryInternal(const char16_t* pDirectory)
	{
		if(pDirectory[0]) // Our code below requires at least one char in the string.
		{
			Path::PathString8 directory8;
			uint32_t nLength = ConvertPath(directory8, pDirectory);

			Path::StripTrailingSeparator(&directory8[0], nLength);

			const int result = mkdir(directory8.c_str(), 0777);
			return ((result == 0) || (errno == EEXIST));
		}

		return false;
	}
}

///////////////////////////////////////////////////////////////////////////////
// Create
//
// This function does a smart directory create. It doesn't require that the 
// parent directory exist beforehand as with conventional directory creation
// API functions.
// 
EAIO_API bool Directory::Create(const char32_t* pDirectory)
{
	Path::PathString16 path16;
	ConvertPath(path16, pDirectory);
	return Directory::Create(path16.c_str());
}

EAIO_API bool Directory::Create(const char16_t* pDirectory)
{
	using namespace Path;

	bool success(false);

	if(pDirectory[0])
	{
		PathString16 fullDirPath(pDirectory);
		Path::EnsureTrailingSeparator(fullDirPath);
		
		char16_t scratchPath[kMaxPathLength];

		success = true;

		PathString16::iterator firstNewDirIt = NULL; // Mark the top-most directory that we created; if we need to do a rollback, we recursively remove this directory.

		for(PathString16::iterator it = GetPathComponentEnd(fullDirPath.begin(), fullDirPath.end(), 1); it != fullDirPath.end(); it = GetPathComponentEnd(it, fullDirPath.end(), 1))
		{
			uint32_t nLength = (uint32_t)(it - fullDirPath.begin() + 1);
			if(nLength >= (uint32_t)kMaxDirectoryLength)
			{
				success = false;
				break;
			}

			EA::StdC::Strlcpy(scratchPath, fullDirPath.c_str(), nLength);
			if(!Directory::Exists(scratchPath))
			{
				if(!CreateDirectoryInternal(scratchPath))
				{
					success = false;
					break;
				}
				else if(!firstNewDirIt)
					firstNewDirIt = it;
			}
		}

		if(!success && firstNewDirIt)
		{
			EA::StdC::Strlcpy(scratchPath, fullDirPath.c_str(), firstNewDirIt - fullDirPath.begin() + 1);
			Directory::Remove(scratchPath);
		}
	}

	return success;
}

EAIO_API bool Directory::Create(const char* pDirectory)
{
	// This function currently requires UTF8 path strings.

	EA::IO::Path::PathString16 path16;
	ConvertPath(path16, pDirectory);

	return Directory::Create(path16.c_str());
}

namespace
{
	// This function uses wchar_t instead of char16_t and char32_t because the DirectoryIterator
	// class is currently defined in terms of wchar_t, and we use it below.
	// The logic in this module, for efficiency purposes, requires that pDirectory is non-const and 
	// that at least one character can be appended to it.
	bool RemoveDirectoryRecursiveInternalW(wchar_t* pDirectory, size_t pathLen)
	{
		bool success = false;

		if(pDirectory[0])
		{
			DirectoryIterator            di;
			DirectoryIterator::EntryList entryList(DirectoryIterator::EntryList::allocator_type(EASTL_NAME_VAL(EAIO_ALLOC_PREFIX "FileUtil")));
			size_t                       namePos = pathLen;

			success = true; // True until found to be false.
			
			if(di.Read(pDirectory, entryList, 0, kDirectoryEntryFile | kDirectoryEntryDirectory))
			{
				// Make sure the directory ends in a path separator. Note: If we have a
				// relative drive specification (c:), we don't want to add a backslash to it!
				if(pathLen)
				{
					wchar_t lastChar = pDirectory[pathLen - 1];

					if(!IsFilePathSeparator(lastChar) && (lastChar != EA_FILE_PATH_DRIVE_SEPARATOR_16) && (pathLen < (kMaxPathLength - 1)))
						pDirectory[namePos++] = EA_FILE_PATH_SEPARATOR_8;
				}

				for(DirectoryIterator::EntryList::const_iterator it(entryList.begin()), itEnd(entryList.end()); it != itEnd; ++it)
				{
					const DirectoryIterator::Entry& ent = *it;
					const eastl_size_t nameLen = ent.msName.length();

					if((nameLen + pathLen) > (kMaxPathLength - 1))
						success = false;
					else
					{
						ent.msName.copy(pDirectory + namePos, nameLen);
						pDirectory[namePos + nameLen] = 0;

						if(ent.mType == kDirectoryEntryDirectory)
						{
							if(!RemoveDirectoryRecursiveInternalW(pDirectory, namePos + nameLen))
								success = false;
						}
						else
						{
							if(!File::Remove(pDirectory))
								success = false;
						}
					}
				}
			}

			pDirectory[pathLen] = 0;
			
			if(!Directory::Remove(pDirectory, false))
				success = false;
		}

		return success;
	}

	bool RemoveDirectoryRecursiveInternal(char16_t* pDirectory, size_t pathLen) 
	{
		#if (EA_WCHAR_SIZE == 1)
			Path::PathString16 path16(pDirectory, (eastl_size_t)pathLen);
			char path8[kMaxPathLength];
			int nStrlen = EA::StdC::Strlcpy(path8, path16.c_str(), kMaxPathLength, pathLen);
			return RemoveDirectoryRecursiveInternalW((wchar_t*)path8, nStrlen);

		#elif(EA_WCHAR_SIZE == 2) // if wchar_t == char16_t
			return RemoveDirectoryRecursiveInternalW((wchar_t*)pDirectory, pathLen);

		#else
			Path::PathString16 path16(pDirectory, (eastl_size_t)pathLen);
			char32_t path32[kMaxPathLength];
			int nStrlen = EA::StdC::Strlcpy(path32, path16.c_str(), kMaxPathLength, pathLen);
			return RemoveDirectoryRecursiveInternalW((wchar_t*)path32, nStrlen);
		#endif
	}

} // namespace

///////////////////////////////////////////////////////////////////////////////
// Remove
//
EAIO_API bool Directory::Remove(const char32_t* pDirectory, bool bAllowRecursiveRemoval)
{
	Path::PathString16 path16;
	ConvertPath(path16, pDirectory);
	return Directory::Remove(path16.c_str(), bAllowRecursiveRemoval);
}

EAIO_API bool Directory::Remove(const char16_t* pDirectory, bool bAllowRecursiveRemoval)
{
	if(bAllowRecursiveRemoval)
	{
		// Create a mutable version of the path.
		char16_t path[kMaxPathLength];
		EA::StdC::Strlcpy(path, pDirectory, kMaxPathLength);

		return RemoveDirectoryRecursiveInternal(path, EA::StdC::Strlen(path));
	}
	else // Non-recursive 
	{

			Path::PathString8 directory8;
			uint32_t nLength = ConvertPath(directory8, pDirectory);

			Path::StripTrailingSeparator(&directory8[0], nLength);

				return (rmdir(directory8.c_str()) == 0);

	}
}

EAIO_API bool Directory::Remove(const char* pDirectory, bool bAllowRecursiveRemoval)
{
		if(bAllowRecursiveRemoval)
		{
			// This pathway currently requires UTF8 path strings.
			EA::IO::Path::PathString16 path16;
			ConvertPath(path16, pDirectory);

			return Directory::Remove(path16.c_str(), bAllowRecursiveRemoval);
		}
		else
		{
			Path::PathString8 directory8(pDirectory);
			Path::StripTrailingSeparator(&directory8[0], directory8.length());

			return (rmdir(directory8.c_str()) == 0);
		}
}

///////////////////////////////////////////////////////////////////////////////
// Move
//
// This approach of using File::Move may not work on all platforms. If you need it to work on some 
// platform where it doesn't work, contact the maintainers of this package to have it implemented.

EAIO_API bool Move(const char32_t* pDirectorySource, const char32_t* pDirectoryDestination, bool bOverwriteIfPresent)
{
	if(Directory::Exists(pDirectorySource)) // This doubles as verifying that pDirectorySource is a directory.
		return File::Move(pDirectorySource, pDirectoryDestination, bOverwriteIfPresent);
	return false;
}

EAIO_API bool Move(const char16_t* pDirectorySource, const char16_t* pDirectoryDestination, bool bOverwriteIfPresent)
{
	if(Directory::Exists(pDirectorySource)) // This doubles as verifying that pDirectorySource is a directory.
		return File::Move(pDirectorySource, pDirectoryDestination, bOverwriteIfPresent);
	return false;
}

EAIO_API bool Move(const char* pDirectorySource, const char* pDirectoryDestination, bool bOverwriteIfPresent)
{
	if(Directory::Exists(pDirectorySource))
		return File::Move(pDirectorySource, pDirectoryDestination, bOverwriteIfPresent);
	return false;
}

///////////////////////////////////////////////////////////////////////////////
// Rename
//
EAIO_API bool Directory::Rename(const char32_t* pDirectoryOld, const char32_t* pDirectoryNew)
{
	Path::PathString8 pathOld8, pathNew8;
	ConvertPath(pathOld8, pDirectoryOld);
	ConvertPath(pathNew8, pDirectoryNew);

	return File::Rename(pathOld8.c_str(), pathNew8.c_str());
}

EAIO_API bool Directory::Rename(const char16_t* pDirectoryOld, const char16_t* pDirectoryNew)
{
		char pPathSource8[kMaxPathLength];
		EA::StdC::Strlcpy(pPathSource8, pDirectoryOld, kMaxPathLength);

		char pPathDestination8[kMaxPathLength];
		EA::StdC::Strlcpy(pPathDestination8, pDirectoryNew, kMaxPathLength);

		// The NX has a non-standard rename implementation so we must use the nn version
			return rename(pPathSource8, pPathDestination8) == 0;

}

EAIO_API bool Directory::Rename(const char* pDirectoryOld, const char* pDirectoryNew)
{
		// The NX has a non-standard rename implementation so we must use the nn version
			// Question: Does this function call require that path separators be absent from the end of the dir path?
			return rename(pDirectoryOld, pDirectoryNew) == 0;
}

///////////////////////////////////////////////////////////////////////////////
// Copy
//
namespace
{
	// This is defined in terms of wchar_t because it uses DirectoryIterator, 
	// which itself is wchar_t.
	bool CopyW(const wchar_t* pDirectorySource, const wchar_t* pDirectoryDestination, bool bRecursive, bool bOverwriteIfAlreadyPresent)
	{
		using namespace EA::IO::Path;

		bool bResult;

		PathStringW sourceW(pDirectorySource);
		Path::Normalize(sourceW);
		PathStringW destW(pDirectoryDestination);
		Path::Normalize(destW);

		bResult = Directory::Exists(sourceW.c_str());

		if(bResult)
		{
			bResult = Directory::EnsureExists(destW.c_str());

			if(bResult)
			{
				DirectoryIterator            directoryIterator;
				DirectoryIterator::EntryList entryList(DirectoryIterator::EntryList::allocator_type(EASTL_NAME_VAL(EAIO_ALLOC_PREFIX "EAFileNotification/FSEntry")));

				directoryIterator.Read(sourceW.c_str(), entryList, NULL, bRecursive ? kDirectoryEntryDirectory | kDirectoryEntryFile : kDirectoryEntryFile);

				for(DirectoryIterator::EntryList::iterator it(entryList.begin()); it != entryList.end(); ++it)
				{
					DirectoryIterator::Entry& entry = *it;

					PathStringW sourcePathW(sourceW);
					PathStringW destPathW(destW);

					Path::Join(sourcePathW, entry.msName.c_str());
					Path::Join(destPathW, entry.msName.c_str());

					if((entry.mType == kDirectoryEntryDirectory) && bRecursive)
					{
						if(!Directory::Copy(sourcePathW.c_str(), destPathW.c_str(), bOverwriteIfAlreadyPresent))
							bResult = false;
					}
					else if(entry.mType == kDirectoryEntryFile)
					{
						if(!File::Copy(sourcePathW.c_str(), destPathW.c_str(), bOverwriteIfAlreadyPresent))
							bResult = false;
					}
				}
			}
		}

		return bResult;
	}
}

EAIO_API bool Directory::Copy(const char32_t* pDirectorySource, const char32_t* pDirectoryDestination, bool bRecursive, bool bOverwriteIfAlreadyPresent)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 4) // if wchar_t == char32_t
		return CopyW(pDirectorySource, pDirectoryDestination, bRecursive, bOverwriteIfAlreadyPresent);
	#else
		EA::IO::Path::PathStringW directorySourceW;
		ConvertPath(directorySourceW, pDirectorySource);

		EA::IO::Path::PathStringW directoryDestinationW;
		ConvertPath(directoryDestinationW, pDirectoryDestination);

		return CopyW(directorySourceW.c_str(), directoryDestinationW.c_str(), bRecursive, bOverwriteIfAlreadyPresent);
	#endif
}

EAIO_API bool Directory::Copy(const char16_t* pDirectorySource, const char16_t* pDirectoryDestination, bool bRecursive, bool bOverwriteIfAlreadyPresent)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 2) // if wchar_t == char16_t
		return CopyW(pDirectorySource, pDirectoryDestination, bRecursive, bOverwriteIfAlreadyPresent);
	#else
		EA::IO::Path::PathStringW directorySourceW;
		ConvertPath(directorySourceW, pDirectorySource);

		EA::IO::Path::PathStringW directoryDestinationW;
		ConvertPath(directoryDestinationW, pDirectoryDestination);

		return CopyW(directorySourceW.c_str(), directoryDestinationW.c_str(), bRecursive, bOverwriteIfAlreadyPresent);
	#endif
}

EAIO_API bool Directory::Copy(const char* pDirectorySource, const char* pDirectoryDestination, bool bRecursive, bool bOverwriteIfAlreadyPresent)
{
	// This function currently requires UTF8 path strings.

	#if(EA_WCHAR_SIZE == 1) // if wchar_t == char
		return CopyW(pDirectorySource, pDirectoryDestination, bRecursive, bOverwriteIfAlreadyPresent);
	#else
		EA::IO::Path::PathStringW directorySourceW;
		ConvertPath(directorySourceW, pDirectorySource);

		EA::IO::Path::PathStringW directoryDestinationW;
		ConvertPath(directoryDestinationW, pDirectoryDestination);

		return CopyW(directorySourceW.c_str(), directoryDestinationW.c_str(), bRecursive, bOverwriteIfAlreadyPresent);
	#endif
}

///////////////////////////////////////////////////////////////////////////////
// SetAttributes
//
static bool SetAttributesW(const wchar_t* pPath, int nAttributeMask, bool bEnable, bool bRecursive, bool bIncludeBaseDirectory)
{
	using namespace EA::IO::Path;

	bool bResult = false;

	if(*pPath)
	{
		bResult = true;

		PathStringW baseW(pPath);
		Path::Normalize(baseW);

		if(bIncludeBaseDirectory)
			bResult = Directory::SetAttributes(baseW.c_str(), nAttributeMask, bEnable);

		if(bResult)
		{
			DirectoryIterator            directoryIterator;
			DirectoryIterator::EntryList entryList(DirectoryIterator::EntryList::allocator_type(EASTL_NAME_VAL(EAIO_ALLOC_PREFIX "EAFileNotification/FSEntry")));

			bResult = (directoryIterator.Read(baseW.c_str(), entryList, NULL, bRecursive ? kDirectoryEntryDirectory | kDirectoryEntryFile : kDirectoryEntryFile) != 0);

			if(bResult)
			{
				for(DirectoryIterator::EntryList::iterator it(entryList.begin()); it != entryList.end(); ++it)
				{
					DirectoryIterator::Entry& entry = *it;

					PathStringW pathW(baseW);
					Path::Join(pathW, entry.msName.c_str());

					if((entry.mType == kDirectoryEntryDirectory) && bRecursive)
					{
						if(!Directory::SetAttributes(pathW.c_str(), nAttributeMask, bEnable, true, true))
							bResult = false;
					}
					else if(entry.mType == kDirectoryEntryFile)
					{
						if(!File::SetAttributes(pathW.c_str(), nAttributeMask, bEnable))
							bResult = false;
					}
				}
			}
		}
	}

	return bResult;
}

EAIO_API bool Directory::SetAttributes(const char32_t* pPath, int nAttributeMask, bool bEnable, bool bRecursive, bool bIncludeBaseDirectory)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 4)
		return SetAttributesW(pPath, nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#else
		EA::IO::Path::PathStringW pathW;
		ConvertPath(pathW, pPath);

		return SetAttributesW(pathW.c_str(), nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#endif
}

EAIO_API bool Directory::SetAttributes(const char16_t* pPath, int nAttributeMask, bool bEnable, bool bRecursive, bool bIncludeBaseDirectory)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 2) // if wchar_t == char16_t
		return SetAttributesW(pPath, nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#else
		EA::IO::Path::PathStringW pathW;
		ConvertPath(pathW, pPath);

		return SetAttributesW(pathW.c_str(), nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#endif
}

EAIO_API bool Directory::SetAttributes(const char* pPath, int nAttributeMask, bool bEnable, bool bRecursive, bool bIncludeBaseDirectory)
{
	// This function currently requires UTF8 path strings.
	#if (EA_WCHAR_SIZE == 1)
		return SetAttributesW(pPath, nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#else
		EA::IO::Path::PathStringW pathW;
		ConvertPath(pathW, pPath);

		return SetAttributes(pathW.c_str(), nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
	#endif
}

///////////////////////////////////////////////////////////////////////////////
// GetTime
//
EAIO_API time_t Directory::GetTime(const char32_t* pPath, FileTimeType timeType)
{
	return File::GetTime(pPath, timeType);
}

EAIO_API time_t Directory::GetTime(const char16_t* pPath, FileTimeType timeType)
{
	return File::GetTime(pPath, timeType);
}

EAIO_API time_t Directory::GetTime(const char* pPath, FileTimeType timeType)
{
	return File::GetTime(pPath, timeType);
}

///////////////////////////////////////////////////////////////////////////////
// SetTime
//
EAIO_API bool Directory::SetTime(const char32_t* pPath, int nFileTimeTypeFlags, time_t nTime)
{
	return File::SetTime(pPath, nFileTimeTypeFlags, nTime);
}

EAIO_API bool Directory::SetTime(const char16_t* pPath, int nFileTimeTypeFlags, time_t nTime)
{
	return File::SetTime(pPath, nFileTimeTypeFlags, nTime);
}

EAIO_API bool Directory::SetTime(const char* pPath, int nFileTimeTypeFlags, time_t nTime)
{
	return File::SetTime(pPath, nFileTimeTypeFlags, nTime);
}
 

///////////////////////////////////////////////////////////////////////////////
// GetCurrentWorkingDirectory
//
EAIO_API int Directory::GetCurrentWorkingDirectory(char32_t* pDirectory, uint32_t nPathCapacity)
{
	char directory8[kMaxPathLength];
	int     result = Directory::GetCurrentWorkingDirectory(directory8, kMaxPathLength);

	if(result > 0) // If succeeded...
	{
		result = EA::StdC::Strlcpy(pDirectory, directory8, nPathCapacity); // Copy to the user-supplied pDirectory.

		if((result > 0) && (result < (int)nPathCapacity)) // If there wasn't an error and if there was enough space...
			return result;
	}

	return 0;
}

EAIO_API int Directory::GetCurrentWorkingDirectory(char16_t* pDirectory, uint32_t nPathCapacity)
{

		char pPath8[kMaxDirectoryLength];
		const char* const pResult = getcwd(pPath8, kMaxDirectoryLength - 6); // '- 6' so that a '/' can possibly be appended. UTF8 can burn 6 bytes for a single character encoding.

		if(pResult)
		{
			size_t nStrlen = EA::StdC::Strlcpy(pDirectory, (char*)pPath8, kMaxDirectoryLength - 2, kLengthNull); // -2 so we have space for possible trailing '\' and '\0'.

			if(Path::EnsureTrailingSeparator(pDirectory, nPathCapacity))
				nStrlen++;
			return (int)nStrlen;
		}

		pDirectory[0] = 0;
		return 0;

}

EAIO_API int Directory::GetCurrentWorkingDirectory(char* pDirectory, uint32_t nPathCapacity)
{
		const char* const pResult = getcwd(pDirectory, nPathCapacity);

		if(pResult)
		{
			Path::EnsureTrailingSeparator(pDirectory, nPathCapacity);
			return (int)EA::StdC::Strlen(pDirectory);
		}

		pDirectory[0] = 0;
		return 0;
}

///////////////////////////////////////////////////////////////////////////////
// SetCurrentWorkingDirectory
//
EAIO_API bool Directory::SetCurrentWorkingDirectory(const char32_t* pDirectory)
{
	char directory8[kMaxPathLength];
	int     result = EA::StdC::Strlcpy(directory8, pDirectory, kMaxPathLength);

	if((result > 0) && (result < kMaxPathLength)) // If succeeded...
		return Directory::SetCurrentWorkingDirectory(directory8);

	return false;
}

EAIO_API bool Directory::SetCurrentWorkingDirectory(const char16_t* pDirectory)
{

		char directory8[kMaxPathLength];
		EA::StdC::Strlcpy(directory8, pDirectory, kMaxPathLength);

		return chdir(directory8) == 0;

}

EAIO_API bool Directory::SetCurrentWorkingDirectory(const char* pDirectory)
{
		// Question: Does this function call require that path separators be absent from the end of the dir path?
		return chdir(pDirectory) == 0;
}

static bool IsDirectoryEmptyW(const wchar_t* pDirectory, int nDirectoryEntryFlags, bool bRecursive)
{
	EA::IO::DirectoryIterator::EntryList entryList;
	EA::IO::DirectoryIterator it;

	if(bRecursive)
		return it.ReadRecursive(pDirectory, entryList, NULL, nDirectoryEntryFlags, true, true, 1, false) == 0;

	return it.Read(pDirectory, entryList, NULL, nDirectoryEntryFlags, 1, false) == 0;
}

EAIO_API bool Directory::IsDirectoryEmpty(const char32_t* pDirectory, int nDirectoryEntryFlags, bool bRecursive)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 4)
		return IsDirectoryEmptyW(pDirectory, nDirectoryEntryFlags, bRecursive);
	#else
		EA::IO::Path::PathStringW directoryW;
		ConvertPath(directoryW, pDirectory);

		return IsDirectoryEmptyW(directoryW.c_str(), nDirectoryEntryFlags, bRecursive);
	#endif
}

EAIO_API bool Directory::IsDirectoryEmpty(const char16_t* pDirectory, int nDirectoryEntryFlags, bool bRecursive)
{
	#if !EA_WCHAR_UNIQUE && (EA_WCHAR_SIZE == 2)                // if wchar_t == char16_t
		return IsDirectoryEmptyW(pDirectory, nDirectoryEntryFlags, bRecursive);
	#else
		EA::IO::Path::PathStringW directoryW;
		ConvertPath(directoryW, pDirectory);

		return IsDirectoryEmptyW(directoryW.c_str(), nDirectoryEntryFlags, bRecursive);
	#endif
}

EAIO_API bool Directory::IsDirectoryEmpty(const char* pDirectory, int nDirectoryEntryFlags, bool bRecursive)
{
	// This function currently requires UTF8 path strings.
	#if (EA_WCHAR_SIZE == 1)
		return IsDirectoryEmptyW(pDirectory, nDirectoryEntryFlags, bRecursive);
	#else
		EA::IO::Path::PathStringW directoryW;
		ConvertPath(directoryW, pDirectory);

		return IsDirectoryEmptyW(directoryW.c_str(), nDirectoryEntryFlags, bRecursive);
	#endif
}

///////////////////////////////////////////////////////////////////////////////
// GetSpecialDirectory
//
EAIO_API int GetSpecialDirectory(SpecialDirectory specialDirectory, char32_t* pDirectory, 
								 bool bEnsureDirectoryExistence, uint32_t nPathCapacity)
{
	char directory8[kMaxPathLength];

	if(GetSpecialDirectory(specialDirectory, directory8, bEnsureDirectoryExistence, kMaxPathLength) > 0) // If succeeded...
	{
		const int intendedStrlen = EA::StdC::Strlcpy(pDirectory, directory8, nPathCapacity); // Copy to the user-supplied pDirectory.

		if((intendedStrlen > 0) && (intendedStrlen < (int)nPathCapacity)) // If there wasn't an error and if there was enough space...
			return intendedStrlen;
	}

	return -1;
}

EAIO_API int GetSpecialDirectory(SpecialDirectory specialDirectory, char16_t* pDirectory, 
								 bool bEnsureDirectoryExistence, uint32_t nPathCapacity)
{
	pDirectory[0] = 0;

		// better just call 8-bit version and convert, as we don't have a 
		// 16-bit non-eastl::string sprintf available any more.
		
		char directory8[kMaxDirectoryLength];

		if(GetSpecialDirectory(specialDirectory, directory8, bEnsureDirectoryExistence, kMaxDirectoryLength) > 0)
		{
			const int intendedStrlen = EA::StdC::Strlcpy(pDirectory, directory8, nPathCapacity);

			if((intendedStrlen >= 0) && (intendedStrlen < (int)nPathCapacity))
				return intendedStrlen;
		}

		pDirectory[0] = 0;
		return -1;

}

///////////////////////////////////////////////////////////////////////////////
// Reserved Windows path names
//
// These reserved words (alone or with any extension) cannot be used 
// as the name of a file, directory, server, or volume. We define these
// outside #ifdef EA_PLATFORM_WINDOWS because this function is meant to 
// be able to test Win32 paths while running under Unix, etc.

static const char16_t kCON[]   = { 'c', 'o', 'n', 0 };
static const char16_t kPRN[]   = { 'p', 'r', 'n', 0 };
static const char16_t kAUX[]   = { 'a', 'u', 'x', 0 };
static const char16_t kCLOCK[] = { 'c', 'l', 'o', 'c', 'k', '$', 0 };
static const char16_t kNUL[]   = { 'n', 'u', 'l', 0 };
static const char16_t kCOM1[]  = { 'c', 'o', 'm', '1', 0 };
static const char16_t kCOM2[]  = { 'c', 'o', 'm', '2', 0 };
static const char16_t kCOM3[]  = { 'c', 'o', 'm', '3', 0 };
static const char16_t kCOM4[]  = { 'c', 'o', 'm', '4', 0 };
static const char16_t kCOM5[]  = { 'c', 'o', 'm', '5', 0 };
static const char16_t kCOM6[]  = { 'c', 'o', 'm', '6', 0 };
static const char16_t kCOM7[]  = { 'c', 'o', 'm', '7', 0 };
static const char16_t kCOM8[]  = { 'c', 'o', 'm', '8', 0 };
static const char16_t kCOM9[]  = { 'c', 'o', 'm', '9', 0 };
static const char16_t kLPT1[]  = { 'l', 'p', 't', '1', 0 };
static const char16_t kLPT2[]  = { 'l', 'p', 't', '2', 0 };
static const char16_t kLPT3[]  = { 'l', 'p', 't', '3', 0 };
static const char16_t kLPT4[]  = { 'l', 'p', 't', '4', 0 };
static const char16_t kLPT5[]  = { 'l', 'p', 't', '5', 0 };
static const char16_t kLPT6[]  = { 'l', 'p', 't', '6', 0 };
static const char16_t kLPT7[]  = { 'l', 'p', 't', '7', 0 };
static const char16_t kLPT8[]  = { 'l', 'p', 't', '8', 0 };
static const char16_t kLPT9[]  = { 'l', 'p', 't', '9', 0 };

static const char16_t* kReservedNamesWin32[] =
{
	kCON,  kPRN,  kAUX,  kCLOCK, kNUL,
	kCOM1, kCOM2, kCOM3, kCOM4,  kCOM5,
	kCOM6, kCOM7, kCOM8, kCOM9,  kLPT1,
	kLPT2, kLPT3, kLPT4, kLPT5,  kLPT6,
	kLPT7, kLPT8, kLPT9,
};

bool IsFileNameCharValid(char32_t c, FileSystem fileSystemType)
{
	switch (fileSystemType)
	{
		case kFileSystemUnix:       // General Unix paths
		case kFileSystemISO9660:
		case kFileSystemJoliet:
		case kFileSystemUDF:
		case kFileSystemNone:
			return (c != '/');

		case kFileSystemWindows:
		case kFileSystemFAT:
		case kFileSystemFATX:
		case kFileSystemFAT32:
		case kFileSystemNTFS:
		case kFileSystemUDFX:
		default:
			return ((c != '<') && (c != '>') && (c != ':') && (c != '\\') &&
					(c != '/') && (c != '\"') && (c != '|') && (c != '*') && (c != '?'));
	}

	// return true;  // The above switch handles all possibilities.
}

///////////////////////////////////////////////////////////////////////////////
// IsFileNameStringValid
//
// Returns true if the input file name is valid for the file system.
//
bool IsFileNameStringValid(const char32_t* pName, FileSystem fileSystemType)
{
	char16_t name16[kMaxPathLength];
	EA::StdC::Strlcpy(name16, pName, kMaxPathLength);
	return IsFileNameStringValid(name16, fileSystemType); 
}

bool IsFileNameStringValid(const char* pName, FileSystem fileSystemType);

bool IsFileNameStringValid(const char16_t* pName, FileSystem fileSystemType);

bool IsDirectoryNameStringValid(const char* pName, FileSystem fileSystemType);

bool IsDirectoryNameStringValid(const char32_t* pName, FileSystem fileSystemType)
{
	return IsFileNameStringValid(pName, fileSystemType); // This works for all currently supported platforms.
}

bool IsDirectoryNameStringValid(const char16_t* pName, FileSystem fileSystemType)
{
	return IsFileNameStringValid(pName, fileSystemType); // This works for all currently supported platforms.
}

///////////////////////////////////////////////////////////////////////////////
// IsFilePathStringValid
//
// Here are some helper URLs from Microsoft, though they are actually not complete:
//    http://msdn.microsoft.com/library/default.asp?url=/library/en-us/dnfiles/html/msdn_longfile.asp
//    http://msdn.microsoft.com/library/default.asp?url=/library/en-us/fileio/storage_7mn9.asp
//    http://msdn.microsoft.com/library/default.asp?url=/library/en-us/fileio/volref_6wfi.asp
//    http://msdn.microsoft.com/library/default.asp?url=/library/en-us/vccore98/HTML/_core_device_names_for_windows.asp
//
// Recognized file system types include:
//     Unix:      UNIX, 
//     Macintosh: HFS, 
//     Windows:   FAT (same as VFAT for Windows 95 and later), HPFS, NTFS 
//     CDROM:     UDF, CDFS (Windows), Joliet, Rockridge (Unix compatible)

bool IsFilePathStringValid(const char32_t* pPath, FileSystem fileSystemType)
{
	char16_t path16[kMaxPathLength];
	EA::StdC::Strlcpy(path16, pPath, kMaxPathLength);
	return IsFilePathStringValid(path16, fileSystemType);
}

bool IsFilePathStringValid(const char* pPath, FileSystem fileSystemType);

bool IsFilePathStringValid(const char16_t* pPath, FileSystem fileSystemType);

#if EA_WCHAR_UNIQUE

	#ifdef EAIO_UNICODE_CONST_CHAR_PTR_CAST
	#undef EAIO_UNICODE_CONST_CHAR_PTR_CAST
	#endif
	
	#ifdef EAIO_UNICODE_CHAR_PTR_CAST
	#undef EAIO_UNICODE_CHAR_PTR_CAST
	#endif

	#if (EA_WCHAR_SIZE == 2)
		#define EAIO_UNICODE_CONST_CHAR_PTR_CAST(x) reinterpret_cast<const char16_t *>(x)
		#define EAIO_UNICODE_CHAR_PTR_CAST(x) reinterpret_cast<char16_t *>(x)
	#else
		#define EAIO_UNICODE_CONST_CHAR_PTR_CAST(x) reinterpret_cast<const char32_t *>(x)
		#define EAIO_UNICODE_CHAR_PTR_CAST(x) reinterpret_cast<char32_t *>(x)
	#endif

	namespace File
	{
		EAIO_API bool Exists(const wchar_t* pPath)
		{
			return Exists(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
		}

		EAIO_API bool PatternExists(const wchar_t* pPathPattern)
		{
			return PatternExists(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathPattern));
		}

		EAIO_API bool Create(const wchar_t* pPath, bool bTruncate)
		{
			return Create(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), bTruncate);
		}

		EAIO_API bool Remove(const wchar_t* pPath)
		{
			return Remove(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
		}

		EAIO_API bool Move(const wchar_t* pPathSource, const wchar_t* pPathDestination, bool bOverwriteIfPresent)
		{
			return Move(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathSource), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathDestination), bOverwriteIfPresent);
		}

		EAIO_API bool Copy(const wchar_t* pPathSource, const wchar_t* pPathDestination, bool bOverwriteIfPresent)
		{
			return Copy(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathSource), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathDestination), bOverwriteIfPresent);
		}

		EAIO_API bool Stat(const wchar_t* pPath, StatData& statData)
		{
			return Stat(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), statData);
		}

		EAIO_API size_type GetSize(const wchar_t* pPath)
		{
			return GetSize(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
		}

		EAIO_API bool IsWritable(const wchar_t* pPath)
		{
			return IsWritable(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
		}

		EAIO_API int GetAttributes(const wchar_t* pPath)
		{
			return GetAttributes(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
		}

		EAIO_API bool SetAttributes(const wchar_t* pPath, int nAttributeMask, bool bEnable)
		{
			return SetAttributes(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), nAttributeMask, bEnable);
		}

		EAIO_API time_t GetTime(const wchar_t* pPath, FileTimeType timeType)
		{
			return GetTime(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), timeType);
		}

		EAIO_API bool SetTime(const wchar_t* pPath, int nFileTimeTypeFlags, time_t nTime)
		{
			return SetTime(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), nFileTimeTypeFlags, nTime);
		}

		EAIO_API ResolveAliasResult ResolveAlias(const wchar_t* pPathSource, wchar_t* pPathDestination, uint32_t nDestPathCapacity)
		{
			return ResolveAlias(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPathSource), EAIO_UNICODE_CHAR_PTR_CAST(pPathDestination), nDestPathCapacity);
		}

		EAIO_API bool CreateAlias(const wchar_t* pDestinationPath, const wchar_t* pShortcutPath, 
								  const wchar_t* pShortcutDescription, const wchar_t* pShortcutArguments)
		{
			return CreateAlias(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDestinationPath), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pShortcutPath), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pShortcutDescription), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pShortcutArguments));
		}
	}

	namespace Directory
	{
		EAIO_API bool Exists(const wchar_t* pDirectory)
		{
			return Exists(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory));
		}

		EAIO_API bool EnsureExists(const wchar_t* pDirectory)
		{
			return EnsureExists(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory));
		}

		EAIO_API bool Create(const wchar_t* pDirectory)
		{
			return Create(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory));
		}

		EAIO_API bool Remove(const wchar_t* pDirectory, bool bAllowRecursiveRemoval)
		{
			return Remove(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory), bAllowRecursiveRemoval);
		}

		EAIO_API bool Rename(const wchar_t* pDirectoryOld, const wchar_t* pDirectoryNew)
		{
			return Rename(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectoryOld), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectoryNew));
		}

		EAIO_API bool Copy(const wchar_t* pDirectorySource, const wchar_t* pDirectoryDestination, bool bRecursive, bool bOverwriteIfAlreadyPresent)
		{
			return Copy(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectorySource), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectoryDestination), bRecursive, bOverwriteIfAlreadyPresent);
		}

		EAIO_API bool SetAttributes(const wchar_t* pBaseDirectory, int nAttributeMask, bool bEnable, bool bRecursive, bool bIncludeBaseDirectory)
		{
			return SetAttributes(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pBaseDirectory), nAttributeMask, bEnable, bRecursive, bIncludeBaseDirectory);
		}

		EAIO_API time_t GetTime(const wchar_t* pPath, FileTimeType timeType)
		{
			return GetTime(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), timeType);
		}

		EAIO_API bool SetTime(const wchar_t* pPath, int nFileTimeTypeFlags, time_t nTime)
		{
			return SetTime(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), nFileTimeTypeFlags, nTime);
		}

		EAIO_API int GetCurrentWorkingDirectory(wchar_t* pDirectory, uint32_t nPathCapacity)
		{
			return GetCurrentWorkingDirectory(EAIO_UNICODE_CHAR_PTR_CAST(pDirectory), nPathCapacity);
		}

		EAIO_API bool SetCurrentWorkingDirectory(const wchar_t* pDirectory)
		{
			return SetCurrentWorkingDirectory(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory));
		}

		EAIO_API bool IsDirectoryEmpty(const wchar_t* pDirectory, int nDirectoryEntryFlags, bool bRecursive)
		{
			return IsDirectoryEmpty(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory), nDirectoryEntryFlags, bRecursive);
		}
	}

	EAIO_API bool MakeTempPathName(wchar_t* pDestPath, const wchar_t* pDirectory, const wchar_t* pFileName, const wchar_t* pExtension, uint32_t nDestPathCapacity)
	{
		return MakeTempPathName(EAIO_UNICODE_CHAR_PTR_CAST(pDestPath), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pFileName), EAIO_UNICODE_CONST_CHAR_PTR_CAST(pExtension), nDestPathCapacity);
	}

	EAIO_API int GetTempDirectory(wchar_t* pDirectory, uint32_t nPathCapacity)
	{
		return GetTempDirectory(EAIO_UNICODE_CHAR_PTR_CAST(pDirectory), nPathCapacity);
	}

	EAIO_API bool SetTempDirectory(const wchar_t* pDirectory)
	{
		return SetTempDirectory(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pDirectory));
	}

	EAIO_API int GetDriveName(const wchar_t* pPath, wchar_t* pName)
	{
		return GetDriveName(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), EAIO_UNICODE_CHAR_PTR_CAST(pName));
	}

	EAIO_API int GetDriveSerialNumber(const wchar_t* pPath, wchar_t* pSerialNumber)
	{
		return GetDriveSerialNumber(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), EAIO_UNICODE_CHAR_PTR_CAST(pSerialNumber));
	}

	EAIO_API DriveType GetDriveTypeValue(const wchar_t* pPath)
	{
		return GetDriveTypeValue(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath));
	}

	EAIO_API size_t GetDriveInfo(DriveInfoW* pDriveInfoArray, size_t nDriveInfoArrayCapacity)
	{
		DriveInfo8 driveInfo8Array[10];
		size_t     count = GetDriveInfo(driveInfo8Array, EAArrayCount(driveInfo8Array));
		
		if(count > nDriveInfoArrayCapacity)
			count = nDriveInfoArrayCapacity;

		// Copy to user-supplied drive info, converting to char32_t while doing so.
		for(size_t i = 0; i < count; i++)
		{
			pDriveInfoArray[i].mType = driveInfo8Array[i].mType;
			EA::StdC::Strlcpy(pDriveInfoArray[i].mName, driveInfo8Array[i].mName);
		}

		return count;
	}

	EAIO_API bool IsVolumeAvailable(const wchar_t* pPath, int timeoutMS)
	{
		return IsVolumeAvailable(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), timeoutMS);
	}

	EAIO_API int GetSpecialDirectory(SpecialDirectory specialDirectory, wchar_t* pDirectory, bool bEnsureDirectoryExistence, uint32_t nPathCapacity)
	{
		return GetSpecialDirectory(specialDirectory, EAIO_UNICODE_CHAR_PTR_CAST(pDirectory), bEnsureDirectoryExistence, nPathCapacity);
	}

	bool IsFileNameStringValid(const wchar_t* pName, FileSystem fileSystemType)
	{
		return IsFileNameStringValid(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pName), fileSystemType);
	}

	bool IsDirectoryNameStringValid(const wchar_t* pName, FileSystem fileSystemType)
	{
		return IsDirectoryNameStringValid(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pName), fileSystemType);
	}

	bool IsFilePathStringValid(const wchar_t* pPath, FileSystem fileSystemType)
	{
		return IsFilePathStringValid(EAIO_UNICODE_CONST_CHAR_PTR_CAST(pPath), fileSystemType);
	}

#endif

} // namespace IO

} // namespace EA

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

	EAIO_API EntryFindData* EntryFindFirst(const wchar_t* pDirectoryPath, const wchar_t* pFilterPattern, EntryFindData* pEntryFindData);

	EAIO_API EntryFindData* EntryFindNext(EntryFindData* pEntryFindData);

	EAIO_API void EntryFindFinish(EntryFindData* pEntryFindData);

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

///////////////////////////////////////////////////////////////////////////////
// FnMatch.cpp
//
// Copyright (c) 2006, Electronic Arts Inc. All rights reserved.
// Maintained by Paul Pedriana.
//
// Implements a file path match much like the Unix fnmatch function.
///////////////////////////////////////////////////////////////////////////////

#include <EAIO/EAFileBase.h>
#include <EAIO/internal/Config.h>
#include <EAIO/EAFnMatch.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EACType.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <wchar.h>

namespace EA
{

namespace IO
{

namespace // anonymous
{

///////////////////////////////////////////////////////////////////////////////
// RangeMatch
//
// Helper function for FnMatch.
//
const char* RangeMatch(const char* pPattern, char cSeparator, char test, int fnMatchFlags)
{
	using namespace EA::StdC;

	int     ok;
	char c, c2;
	int     negate = (*pPattern == '!' || *pPattern == '^');

	if(negate)
		++pPattern;

	if(fnMatchFlags & kFNMCaseFold)
		test = Tolower(test);

	for(ok = 0; (c = *pPattern++) != ']'; ) 
	{
		if((c == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
			c = *pPattern++;

		if(c == '\0')
			return NULL;

		if(fnMatchFlags & kFNMCaseFold)
			c = Tolower(c);

		if((*pPattern == '-') && ((c2 = pPattern[1]) != '\0') && (c2 != ']')) 
		{
			pPattern += 2;

			if((c2 == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
				c2 = *pPattern++;

			if(c2 == '\0')
				return NULL;

			if(fnMatchFlags & kFNMCaseFold)
				c2 = Tolower(c2);

			if((uint8_t)c    <= (uint8_t)test &&
			   (uint8_t)test <= (uint8_t)c2)
			{
				ok = 1;
			}
		} 
		else if(c == test)
			ok = 1;
	}

	return (ok == negate) ? NULL : pPattern;
}

const char16_t* RangeMatch(const char16_t* pPattern, char16_t cSeparator, char16_t test, int fnMatchFlags)
{
	using namespace EA::StdC;

	int      ok;
	char16_t c, c2;
	int      negate = (*pPattern == '!' || *pPattern == '^');

	if(negate)
		++pPattern;

	if(fnMatchFlags & kFNMCaseFold)
		test = Tolower(test);

	for(ok = 0; (c = *pPattern++) != ']'; ) 
	{
		if((c == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
			c = *pPattern++;

		if(c == '\0')
			return NULL;

		if(fnMatchFlags & kFNMCaseFold)
			c = Tolower(c);

		if((*pPattern == '-') && ((c2 = pPattern[1]) != '\0') && (c2 != ']')) 
		{
			pPattern += 2;

			if((c2 == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
				c2 = *pPattern++;

			if(c2 == '\0')
				return NULL;

			if(fnMatchFlags & kFNMCaseFold)
				c2 = Tolower(c2);

			if((char16_t)c    <= (char16_t)test &&
			   (char16_t)test <= (char16_t)c2)
			{
				ok = 1;
			}
		} 
		else if(c == test)
			ok = 1;
	}

	return (ok == negate) ? NULL : pPattern;
}

const char32_t* RangeMatch(const char32_t* pPattern, char32_t cSeparator, char32_t test, int fnMatchFlags)
{
	using namespace EA::StdC;

	int      ok;
	char32_t c, c2;
	int      negate = (*pPattern == '!' || *pPattern == '^');

	if(negate)
		++pPattern;

	if(fnMatchFlags & kFNMCaseFold)
		test = Tolower(test);

	for(ok = 0; (c = *pPattern++) != ']'; ) 
	{
		if((c == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
			c = *pPattern++;

		if(c == '\0')
			return NULL;

		if(fnMatchFlags & kFNMCaseFold)
			c = Tolower(c);

		if((*pPattern == '-') && ((c2 = pPattern[1]) != '\0') && (c2 != ']')) 
		{
			pPattern += 2;

			if((c2 == '\\') && (cSeparator != '\\') && ((fnMatchFlags & kFNMNoEscape) == 0))
				c2 = *pPattern++;

			if(c2 == '\0')
				return NULL;

			if(fnMatchFlags & kFNMCaseFold)
				c2 = Tolower(c2);

			if((char32_t)c    <= (char32_t)test &&
			   (char32_t)test <= (char32_t)c2)
			{
				ok = 1;
			}
		} 
		else if(c == test)
			ok = 1;
	}

	return (ok == negate) ? NULL : pPattern;
}

} // namespace

///////////////////////////////////////////////////////////////////////////////
// FnMatch
//
EAIO_API bool FnMatch(const char* EA_RESTRICT pPattern, const char* EA_RESTRICT pString, int fnMatchFlags)
{
	using namespace EA::StdC;

	#if defined(EA_FILE_PATH_SEPARATOR_TYPE_WINDOWS)
		if((fnMatchFlags & kFNMUnixPath) == 0)
			fnMatchFlags |= kFNMDosPath;
	#else
		if((fnMatchFlags & kFNMDosPath) == 0)
			fnMatchFlags |= kFNMUnixPath;
	#endif

	const char* const pStringBegin = pString;
	const char        cSeparator = (fnMatchFlags & kFNMDosPath) ? '\\' : '/';
	char              test;

	for(;;)
	{
		char c = *pPattern++;

		switch (c)
		{
			case '\0':
				if((fnMatchFlags & kFNMLeadingDir) && (*pString == cSeparator))
					return true;

				return (*pString == '\0') ? true : false;

			case '?':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((*pString == '.') && 
					(fnMatchFlags & kFNMPeriod) &&
					((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				++pString;
				break;

			case '*':
				c = *pPattern;

				while(c == '*')
					c = *++pPattern;

				if((*pString == '.') && 
				   (fnMatchFlags & kFNMPeriod) &&
				   ((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				if(c == '\0')
				{
					if(fnMatchFlags & kFNMPathname)
						return (fnMatchFlags & kFNMLeadingDir) || !Strchr(pString, cSeparator);
					else
						return true;
				}

				else if((c == cSeparator) && (fnMatchFlags & kFNMPathname))
				{
					pString = Strchr(pString, cSeparator);

					if(pString == NULL)
						return false;
					break;
				}

				while((test = *pString) != '\0') 
				{
					if(FnMatch(pPattern, pString, (fnMatchFlags & ~kFNMPeriod)))
						return true;

					if((test == cSeparator) && (fnMatchFlags & kFNMPathname))
						break;

					++pString;
				}

				return false;

			case '[':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((pPattern = RangeMatch(pPattern, cSeparator, *pString, fnMatchFlags)) == NULL)
					return false;

				++pString;
				break;

			case '\\':
				if(cSeparator != '\\')  // '\' is always treated as a file path separator when using DOS paths.
				{
					if((fnMatchFlags & kFNMNoEscape) == 0)
					{
						if((c = *pPattern++) == '\0')
						{
							c = '\\';
							--pPattern;
						}
					}
				}
				// Fall through

			default:
				if(c == *pString)
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMCaseFold) && (Tolower(c) == Tolower(*pString)))
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMPrefixDir) && 
						 (*pString == '\0') &&
						 (((c == cSeparator) && (pString != pStringBegin)) || ((pString == (pStringBegin + 1)) && (*pStringBegin == cSeparator))))
				{
					return true;
				}
				else
					return false;

				pString++;
				break;

		} // switch()

	} // for()

} // FnMatch

///////////////////////////////////////////////////////////////////////////////
// FnMatch
//
EAIO_API bool FnMatch(const char16_t* EA_RESTRICT pPattern, const char16_t* EA_RESTRICT pString, int fnMatchFlags)
{
	using namespace EA::StdC;

	#if defined(EA_FILE_PATH_SEPARATOR_TYPE_WINDOWS)
		if((fnMatchFlags & kFNMUnixPath) == 0)
			fnMatchFlags |= kFNMDosPath;
	#else
		if((fnMatchFlags & kFNMDosPath) == 0)
			fnMatchFlags |= kFNMUnixPath;
	#endif

	const char16_t* const pStringBegin = pString;
	const char16_t        cSeparator = (fnMatchFlags & kFNMDosPath) ? '\\' : '/';
	char16_t              test;

	for(;;)
	{
		char16_t c = *pPattern++;

		switch (c)
		{
			case '\0':
				if((fnMatchFlags & kFNMLeadingDir) && (*pString == cSeparator))
					return true;

				return (*pString == '\0') ? true : false;

			case '?':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((*pString == '.') && 
					(fnMatchFlags & kFNMPeriod) &&
					((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				++pString;
				break;

			case '*':
				c = *pPattern;

				while(c == '*')
					c = *++pPattern;

				if((*pString == '.') && 
				   (fnMatchFlags & kFNMPeriod) &&
				   ((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				if(c == '\0')
				{
					if(fnMatchFlags & kFNMPathname)
						return (fnMatchFlags & kFNMLeadingDir) || !Strchr(pString, cSeparator);
					else
						return true;
				}

				else if((c == cSeparator) && (fnMatchFlags & kFNMPathname))
				{
					pString = Strchr(pString, cSeparator);

					if(pString == NULL)
						return false;
					break;
				}

				while((test = *pString) != '\0') 
				{
					if(FnMatch(pPattern, pString, (fnMatchFlags & ~kFNMPeriod)))
						return true;

					if((test == cSeparator) && (fnMatchFlags & kFNMPathname))
						break;

					++pString;
				}

				return false;

			case '[':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((pPattern = RangeMatch(pPattern, cSeparator, *pString, fnMatchFlags)) == NULL)
					return false;

				++pString;
				break;

			case '\\':
				if(cSeparator != '\\')  // '\' is always treated as a file path separator when using DOS paths.
				{
					if((fnMatchFlags & kFNMNoEscape) == 0)
					{
						if((c = *pPattern++) == '\0')
						{
							c = '\\';
							--pPattern;
						}
					}
				}
				// Fall through

			default:
				if(c == *pString)
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMCaseFold) && (Tolower(c) == Tolower(*pString)))
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMPrefixDir) && 
						 (*pString == '\0') &&
						 (((c == cSeparator) && (pString != pStringBegin)) || ((pString == (pStringBegin + 1)) && (*pStringBegin == cSeparator))))
				{
					return true;
				}
				else
					return false;

				pString++;
				break;

		} // switch()

	} // for()

} // FnMatch

///////////////////////////////////////////////////////////////////////////////
// FnMatch
//
EAIO_API bool FnMatch(const char32_t* EA_RESTRICT pPattern, const char32_t* EA_RESTRICT pString, int fnMatchFlags)
{
	using namespace EA::StdC;

	#if defined(EA_FILE_PATH_SEPARATOR_TYPE_WINDOWS)
		if((fnMatchFlags & kFNMUnixPath) == 0)
			fnMatchFlags |= kFNMDosPath;
	#else
		if((fnMatchFlags & kFNMDosPath) == 0)
			fnMatchFlags |= kFNMUnixPath;
	#endif

	const char32_t* const pStringBegin = pString;
	const char32_t        cSeparator = (fnMatchFlags & kFNMDosPath) ? '\\' : '/';
	char32_t              test;

	for(;;)
	{
		char32_t c = *pPattern++;

		switch (c)
		{
			case '\0':
				if((fnMatchFlags & kFNMLeadingDir) && (*pString == cSeparator))
					return true;

				return (*pString == '\0') ? true : false;

			case '?':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((*pString == '.') && 
					(fnMatchFlags & kFNMPeriod) &&
					((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				++pString;
				break;

			case '*':
				c = *pPattern;

				while(c == '*')
					c = *++pPattern;

				if((*pString == '.') && 
				   (fnMatchFlags & kFNMPeriod) &&
				   ((pString == pStringBegin) || ((fnMatchFlags & kFNMPathname) && (pString[-1] == cSeparator))))
				{
					return false;
				}

				if(c == '\0')
				{
					if(fnMatchFlags & kFNMPathname)
						return (fnMatchFlags & kFNMLeadingDir) || !Strchr(pString, cSeparator);
					else
						return true;
				}

				else if((c == cSeparator) && (fnMatchFlags & kFNMPathname))
				{
					pString = Strchr(pString, cSeparator);

					if(pString == NULL)
						return false;
					break;
				}

				while((test = *pString) != '\0') 
				{
					if(FnMatch(pPattern, pString, (fnMatchFlags & ~kFNMPeriod)))
						return true;

					if((test == cSeparator) && (fnMatchFlags & kFNMPathname))
						break;

					++pString;
				}

				return false;

			case '[':
				if(*pString == '\0')
					return false;

				if((*pString == cSeparator) && (fnMatchFlags & kFNMPathname))
					return false;

				if((pPattern = RangeMatch(pPattern, cSeparator, *pString, fnMatchFlags)) == NULL)
					return false;

				++pString;
				break;

			case '\\':
				if(cSeparator != '\\')  // '\' is always treated as a file path separator when using DOS paths.
				{
					if((fnMatchFlags & kFNMNoEscape) == 0)
					{
						if((c = *pPattern++) == '\0')
						{
							c = '\\';
							--pPattern;
						}
					}
				}
				// Fall through

			default:
				if(c == *pString)
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMCaseFold) && (Tolower(c) == Tolower(*pString)))
				{
					// Empty
				}
				else if((fnMatchFlags & kFNMPrefixDir) && 
						 (*pString == '\0') &&
						 (((c == cSeparator) && (pString != pStringBegin)) || ((pString == (pStringBegin + 1)) && (*pStringBegin == cSeparator))))
				{
					return true;
				}
				else
					return false;

				pString++;
				break;

		} // switch()

	} // for()

} // FnMatch

} // namespace IO

} // namespace EA

/////////////////////////////////////////////////////////////////////////////
// EAStreamAdapter.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
//
// Implements adapters for reading and writing basic types in an 
// endian-proper way with the EA::Stream interfaces.
//
// Written by Paul Pedriana
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAStream.h>
#include <EAIO/EAStreamAdapter.h>
#include EA_ASSERT_HEADER
#include <limits.h>

namespace {

	// Swizzling functions, copied from EAEndianConst.h. We don't use
	// the optimized, processor specific versions of these functions
	// defined in EndianValue.h, although perhaps we should consider
	// doing that.

	// The implementations are defined in a simplistic way so that 
	// the compiler can optimize away the logic in each function.
	// These functions are intentionally not optimized with tricks such 
	// as assembly language, compiler intrinsics, or memory tricks, as
	// such things would interfere with the compiler's ability to optimize
	// away these operations.
	inline uint16_t SwizzleUint16(uint16_t x)
	{
		return (uint16_t) ((x >> 8) | (x << 8));
	}

	inline uint32_t SwizzleUint32(uint32_t x)
	{
		// An alternative to the mechanism of using shifts and ors below
		// is to use byte addressing.
		return (uint32_t)
			((x >> 24)               |
			((x << 24) & 0xff000000) |
			((x <<  8) & 0x00ff0000) |
			((x >>  8) & 0x0000ff00)); 
	}

	inline uint64_t SwizzleUint64(uint64_t x)
	{
		return (uint64_t)
			((x        & 0x000000ff) << 56) |
			((x >> 56) & 0x000000ff)        |
			((x        & 0x0000ff00) << 40) |
			((x >> 40) & 0x0000ff00)        |
			((x        & 0x00ff0000) << 24) |
			((x >> 24) & 0x00ff0000)        |
			((x        & 0xff000000) <<  8) |
			((x >>  8) & 0xff000000);

		// Alternative implementation:
		//const uint32_t high32Bits = EASwizzleUint32((uint32_t)(x));
		//const uint32_t low32Bits  = EASwizzleUint32((uint32_t)(x >> 32));
		//return ((uint64_t)high32Bits << 32) | low32Bits;
	}
} // namespace

EAIO_API EA::IO::size_type EA::IO::CopyStream(IStream* pSource, IStream* pDestination, size_type nSize)
{
	char            buffer[2048];
	size_type       nCurrentCount, nRemaining;
	const size_type nSourceSize = pSource->GetSize();

	if(nSourceSize == kSizeTypeError) // If the source size is of undetermined size...
		nSize = kLengthNull;          // Read all of the source.
	else if(nSize > nSourceSize)      // If the user size is too high...
		nSize = nSourceSize;          // Reduce the user size to be the source size.

	for(nRemaining = nSize; nRemaining != 0; nRemaining -= nCurrentCount)
	{
		nCurrentCount = ((nRemaining >= sizeof(buffer)) ? sizeof(buffer) : nRemaining);
		nCurrentCount = pSource->Read(buffer, nCurrentCount);

		if((nCurrentCount == kSizeTypeError) || !pDestination->Write(buffer, nCurrentCount))
			return kSizeTypeError;

		if(nCurrentCount == 0) // If we have read the entire source...
			break;
	}

	return (nSize - nRemaining); // Return the number of bytes copied. Note that nRemaining might be non-zero.
}

EAIO_API bool EA::IO::ReadBool8(IStream* pIS, bool& value)
{
	bool8_t n;

	if(pIS->Read(&n, sizeof(n)) == sizeof(n))
	{
		value = (n != 0);
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadBool8(IStream* pIS, bool* value, size_type count )
{
	return pIS->Read(value, count * sizeof(*value)) == count * sizeof(*value);
}

EAIO_API bool EA::IO::ReadInt8(IStream* pIS, int8_t& value)
{
	return pIS->Read(&value, sizeof(value)) == sizeof(value);
}

EAIO_API bool EA::IO::ReadInt8(IStream* pIS, int8_t* value, size_type count )
{
	return pIS->Read(value, count * sizeof(*value)) == count * sizeof(*value);
}

EAIO_API bool EA::IO::ReadUint8(IStream* pIS, uint8_t& value)
{
	return pIS->Read(&value, sizeof(value)) == sizeof(value);
}

EAIO_API bool EA::IO::ReadUint8(IStream* pIS, uint8_t* value, size_type count )
{
	return pIS->Read(value, count * sizeof(*value)) == count * sizeof(*value);
}

EAIO_API bool EA::IO::ReadUint16(IStream* pIS, uint16_t& value, Endian endianSource)
{
	if(pIS->Read(&value, sizeof(value)) == sizeof(value))
	{
		if(endianSource != kEndianLocal)
			value = SwizzleUint16(value);
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadUint16(IStream* pIS, uint16_t* value, size_type count, Endian endianSource)
{
	if(pIS->Read( value, count * sizeof(*value)) == count * sizeof(*value))
	{
		// Swizzle in place after the read
		if(endianSource != kEndianLocal)
		{
			while(count--)
			{
				const uint16_t c = *value;
				*value++ = SwizzleUint16(c); 
			}
		}
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadInt16(IStream* pIS, int16_t& value, Endian endianSource)
{
	return ReadUint16(pIS, (uint16_t&)value, endianSource);
}

EAIO_API bool EA::IO::ReadInt16(IStream* pIS, int16_t* value, size_type count, Endian endianSource)
{
	return ReadUint16(pIS, (uint16_t*)value, count, endianSource);
}

EAIO_API bool EA::IO::ReadUint32(IStream* pIS, uint32_t& value, Endian endianSource)
{
	if(pIS->Read(&value, sizeof(value)) == sizeof(value))
	{
		if(endianSource != kEndianLocal)
			value = SwizzleUint32(value);
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadUint32(IStream* pIS, uint32_t* value, size_type count, Endian endianSource)
{
	if(pIS->Read(value, count * sizeof(*value)) == count * sizeof(*value))
	{
		// Swizzle in place after the read
		if(endianSource != kEndianLocal)
		{
			while(count--)
			{
				const uint32_t c = *value;
				*value++ = SwizzleUint32(c);
			}
		}
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadInt32(IStream* pIS, int32_t& value, Endian endianSource)
{
	return ReadUint32(pIS, (uint32_t&)value, endianSource);
}

EAIO_API bool EA::IO::ReadInt32(IStream* pIS, int32_t* value, size_type count, Endian endianSource)
{
	return ReadUint32(pIS, (uint32_t*)value, count, endianSource);
}

EAIO_API bool EA::IO::ReadUint64(IStream* pIS, uint64_t& value, Endian endianSource)
{
	if(pIS->Read(&value, sizeof(value)) == sizeof(value))
	{
		if(endianSource != kEndianLocal)
			value = SwizzleUint64(value);
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadUint64(IStream* pIS, uint64_t* value, size_type count, Endian endianSource)
{
	if(pIS->Read(value, count * sizeof(*value)) == count * sizeof(*value))
	{
		// Swizzle in place after the read
		if(endianSource != kEndianLocal)
		{
			while(count--)
			{
				const uint64_t c = *value;
				*value++ = SwizzleUint64(c);
			}
		}
		return true;
	}
	return false;
}

EAIO_API bool EA::IO::ReadInt64(IStream* pIS, int64_t& value, Endian endianSource)
{
   return ReadUint64(pIS, (uint64_t&)value, endianSource);
}

EAIO_API bool EA::IO::ReadInt64(IStream* pIS, int64_t* value, size_type count, Endian endianSource)
{
	return ReadUint64(pIS, (uint64_t*)value, count, endianSource);
}

//EAIO_API bool EA::IO::ReadUint128(IStream* pIS, uint128_t& value, Endian endianSource)
//{
//    if(pIS->Read(&value, sizeof(value)) == sizeof(value))
//    {
//       if(endianSource != kEndianLocal)
//          value = SwizzleUint128(value);
//       return true;
//    }
//    return false;
//}

//EAIO_API bool EA::IO::ReadInt128(IStream* pIS, int128_t& value, Endian endianSource)
//{
//   return ReadUint128(pIS, (uint128_t&)value, endianSource);
//}

union FloatUint32Adapter
{
	float    f32;
	uint32_t u32;
};

union DoubleUint64Adapter
{
	double   d64;
	uint64_t u64;
};

EAIO_API bool EA::IO::ReadFloat(IStream* pIS, float& value, Endian endianSource)
{
	FloatUint32Adapter fu;

	if(ReadUint32(pIS, fu.u32, endianSource))
	{
		value = fu.f32;
		return true;
	}

	return false;
}

EAIO_API bool EA::IO::ReadFloat(IStream* pIS, float* valueArray, size_type count, Endian endianSource)
{
	return ReadUint32(pIS, reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(valueArray)), count, endianSource);
}

EAIO_API bool EA::IO::ReadDouble(IStream* pIS, double& value, Endian endianSource)
{
	DoubleUint64Adapter fu;

	if(ReadUint64(pIS, fu.u64, endianSource))
	{
		value = fu.d64;
		return true;
	}

	return false;
}

EAIO_API bool EA::IO::ReadDouble(IStream* pIS, double* valueArray, size_type count, Endian endianSource)
{
	return ReadUint64(pIS, reinterpret_cast<uint64_t*>(reinterpret_cast<uintptr_t>(valueArray)), count, endianSource);
}

////////////////////////////////
// ReadString
////////////////////////////////

EAIO_API EA::IO::size_type EA::IO::ReadString(IStream* pIS, char* pBuffer, size_type nMaxCount, EA::IO::Endian endianSource)
{
	const off_type nInitialPosition(pIS->GetPosition());

	char   cCurrent;
	uint32_t  nLength(0);
	size_type nCount(0); // Number of chars returned to user.
	size_type nResult;

	if(!ReadUint32(pIS, nLength, endianSource))
		return kSizeTypeError;

	// If no buffer has been provided, just reset the stream and return the length.
	if(!pBuffer)
	{
		pIS->SetPosition(nInitialPosition);
		return (size_type)nLength;
	}

	// Determine how many characters we'll actually read into the buffer.
	// 'nMaxCount - 1' because we want to leave room for terminating NUL.
	size_type nReadLength = (nLength < nMaxCount - 1) ? nLength : nMaxCount - 1;

	while(pBuffer && (nCount < nReadLength)) 
	{
		nResult = pIS->Read(&cCurrent, sizeof(cCurrent));

		if(nResult != sizeof(cCurrent))
			break;

		*pBuffer++ = cCurrent;
		++nCount;
	}

	// We may not have been able to read the entire string out of the stream
	// due to the nMaxCount limit, but we still want to advance the stream's
	// position to the end of the string.
	pIS->SetPosition(nInitialPosition + (off_type)sizeof(uint32_t) + (off_type)nLength);

	if(pBuffer)
		*pBuffer = '\0';

	return nLength; // Note that we return nLength and not nCount.
}

EAIO_API EA::IO::size_type EA::IO::ReadString(IStream* pIS, char16_t* pBuffer, size_type nMaxCount, EA::IO::Endian endianSource)
{
	const off_type nInitialPosition(pIS->GetPosition());

	char16_t  cCurrent;
	uint32_t  nLength(0);
	size_type nCount(0); // Number of chars returned to user.

	if(!ReadUint32(pIS, nLength, endianSource))
		return kSizeTypeError;

	// If no buffer has been provided, just reset the stream and return the length.
	if(!pBuffer)
	{
		pIS->SetPosition(nInitialPosition);
		return (size_type)nLength;
	}

	// Determine how many characters we'll actually read into the buffer.
	// 'nMaxCount - 1' because we want to leave room for terminating NUL.
	size_type nReadLength = (nLength < nMaxCount - 1) ? nLength : nMaxCount - 1;

	while(pBuffer && (nCount < nReadLength)) 
	{
		if(!EA::IO::ReadUint16(pIS, (uint16_t&)cCurrent, endianSource))
			break;

		*pBuffer++ = cCurrent;
		++nCount;
	}

	// We may not have been able to read the entire string out of the stream
	// due to the nMaxCount limit, but we still want to advance the stream's
	// position to the end of the string.
	pIS->SetPosition(nInitialPosition + (off_type)sizeof(uint32_t) + (off_type)(nLength * sizeof(char16_t)));

	if(pBuffer)
		*pBuffer = '\0';

	return nLength; // Note that we return nLength and not nCount.
}

EAIO_API EA::IO::size_type EA::IO::ReadString(IStream* pIS, char32_t* pBuffer, size_type nMaxCount, EA::IO::Endian endianSource)
{
	const off_type nInitialPosition(pIS->GetPosition());

	char32_t  cCurrent;
	uint32_t  nLength(0);
	size_type nCount(0); // Number of chars returned to user.

	if(!ReadUint32(pIS, nLength, endianSource))
		return kSizeTypeError;

	// If no buffer has been provided, just reset the stream and return the length.
	if(!pBuffer)
	{
		pIS->SetPosition(nInitialPosition);
		return (size_type)nLength;
	}

	// Determine how many characters we'll actually read into the buffer.
	// 'nMaxCount - 1' because we want to leave room for terminating NUL.
	size_type nReadLength = (nLength < nMaxCount - 1) ? nLength : nMaxCount - 1;

	while(pBuffer && (nCount < nReadLength)) 
	{
		if(!EA::IO::ReadUint32(pIS, (uint32_t&)cCurrent, endianSource))
			break;

		*pBuffer++ = cCurrent;
		++nCount;
	}

	// We may not have been able to read the entire string out of the stream
	// due to the nMaxCount limit, but we still want to advance the stream's
	// position to the end of the string.
	pIS->SetPosition(nInitialPosition + (off_type)sizeof(uint32_t) + (off_type)(nLength * sizeof(char32_t)));

	if(pBuffer)
		*pBuffer = '\0';

	return nLength; // Note that we return nLength and not nCount.
}

////////////////////////////////
// ReadLine
////////////////////////////////

EAIO_API EA::IO::size_type EA::IO::ReadLine(IStream* pIS, char16_t* pLine, size_type nMaxCount, Endian endianSource)
{
	char16_t  cCurrent;
	size_type nCount(0); // Number of chars in the line, not including the line end characters(s).
	size_type nRead(0);  // Number of chars successfully read from stream. Will be >= nCount (due to presence of newlines).
	size_type nResult;
	off_type  nInitialPosition(0);
	char16_t  cr, lf;

	if(!pLine)
		nInitialPosition = pIS->GetPosition();

	if(endianSource == kEndianLocal)
	{
		cr = '\r';
		lf = '\n';
	}
	else
	{
		cr = SwizzleUint16('\r');
		lf = SwizzleUint16('\n');
	}

	for(;;)
	{
		// We are reading one character at a time, which can be slow if the stream is 
		// not buffered. We read one character at a time because we don't want to read
		// past the end of the line and thus trigger seeks, which may not even be possible
		// for some streams.
		nResult = pIS->Read(&cCurrent, sizeof(cCurrent));

		if(nResult == sizeof(cCurrent))
		{
			++nRead;

			if((cCurrent == cr) || (cCurrent == lf))
			{
				// It's possible that we have a "\n" or "\r\n" sequence, and we want 
				// to read past the sequence, but not past anything else. This code here takes
				// care not to read past the first "\n" in a "\n\n" sequence, but is smart 
				// enough to read past the just first "\r\n" in a "\r\n\r\n" sequence.
				char16_t cNext = cCurrent;

				if(cCurrent == cr) // If we have a "\r", then we read again, expecting a "\n".
					nResult = (size_type)pIS->Read(&cNext, sizeof(cNext));

				if(cNext != lf)
				{
					// We have encountered an unexpected sequence: We have a "\rx" instead of "\n" or "\r\n".
					// This call requires a stream that can back up.
					pIS->SetPosition(-(off_type)sizeof(cNext), kPositionTypeCurrent);
				}

				break;
			}
			else
			{
				if(pLine && (nCount < (nMaxCount - 1))) // '- 1' because we want to leave room for terminating null.
				{
					if(endianSource != kEndianLocal)
						cCurrent = SwizzleUint16(cCurrent);

					*pLine++ = cCurrent;
				}

				++nCount;
			}
		}
		else
		{
			// In this case, there was nothing left to read in the file.
			// We need to differentiate between an empty line vs. nothing 
			// left to read in the file. To deal with that we return kSizeTypeDone.
			if(nRead == 0)
				nCount = kSizeTypeDone;

			break;
		}
	}

	if(pLine)
		*pLine = 0;
	else
		pIS->SetPosition(nInitialPosition);

	return nCount;
}

EAIO_API EA::IO::size_type EA::IO::ReadLine(IStream* pIS, char32_t* pLine, size_type nMaxCount, Endian endianSource)
{
	char32_t  cCurrent;
	size_type nCount(0); // Number of chars in the line, not including the line end characters(s).
	size_type nRead(0);  // Number of chars successfully read from stream. Will be >= nCount (due to presence of newlines).
	size_type nResult;
	off_type  nInitialPosition(0);
	char32_t  cr, lf;

	if(!pLine)
		nInitialPosition = pIS->GetPosition();

	if(endianSource == kEndianLocal)
	{
		cr = '\r';
		lf = '\n';
	}
	else
	{
		cr = SwizzleUint32('\r');
		lf = SwizzleUint32('\n');
	}

	for(;;)
	{
		// We are reading one character at a time, which can be slow if the stream is 
		// not buffered. We read one character at a time because we don't want to read
		// past the end of the line and thus trigger seeks, which may not even be possible
		// for some streams.
		nResult = pIS->Read(&cCurrent, sizeof(cCurrent));

		if(nResult == sizeof(cCurrent))
		{
			++nRead;

			if((cCurrent == cr) || (cCurrent == lf))
			{
				// It's possible that we have a "\n" or "\r\n" sequence, and we want 
				// to read past the sequence, but not past anything else. This code here takes
				// care not to read past the first "\n" in a "\n\n" sequence, but is smart 
				// enough to read past the just first "\r\n" in a "\r\n\r\n" sequence.
				char32_t cNext = cCurrent;

				if(cCurrent == cr) // If we have a "\r", then we read again, expecting a "\n".
					nResult = (size_type)pIS->Read(&cNext, sizeof(cNext));

				if(cNext != lf)
				{
					// We have encountered an unexpected sequence: We have a "\rx" instead of "\n" or "\r\n".
					// This call requires a stream that can back up.
					pIS->SetPosition(-(off_type)sizeof(cNext), kPositionTypeCurrent);
				}

				break;
			}
			else
			{
				if(pLine && (nCount < (nMaxCount - 1))) // '- 1' because we want to leave room for terminating null.
				{
					if(endianSource != kEndianLocal)
						cCurrent = SwizzleUint32(cCurrent);

					*pLine++ = cCurrent;
				}

				++nCount;
			}
		}
		else
		{
			// In this case, there was nothing left to read in the file.
			// We need to differentiate between an empty line vs. nothing 
			// left to read in the file. To deal with that we return kSizeTypeDone.
			if(nRead == 0)
				nCount = kSizeTypeDone;

			break;
		}
	}

	if(pLine)
		*pLine = 0;
	else
		pIS->SetPosition(nInitialPosition);

	return nCount;
}

EAIO_API bool EA::IO::WriteBool8(IStream* pOS, bool value)
{
	const uint8_t n(value ? 1u : 0u);
	return pOS->Write(&n, sizeof(n)) == sizeof(n);
}

EAIO_API bool EA::IO::WriteBool8(IStream* pOS, const bool* value, size_type count)
{
	return pOS->Write(value, count * sizeof(*value));
}

EAIO_API bool EA::IO::WriteInt8(IStream* pOS, int8_t value)
{
	return pOS->Write(&value, sizeof(value)) == sizeof(value);
}

EAIO_API bool EA::IO::WriteInt8(IStream* pOS, const int8_t* value, size_type count)
{
	return pOS->Write(value, count * sizeof(*value));
}

EAIO_API bool EA::IO::WriteUint8(IStream* pOS, uint8_t value)
{
	return pOS->Write(&value, sizeof(value)) == sizeof(value);
}

EAIO_API bool EA::IO::WriteUint8(IStream* pOS, const uint8_t* value, size_type count)
{
	return pOS->Write(value, count * sizeof(*value));
}

EAIO_API bool EA::IO::WriteUint16(IStream* pOS, uint16_t value, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
		value = SwizzleUint16(value);

	return pOS->Write(&value, sizeof(value));
}

EAIO_API bool EA::IO::WriteUint16(IStream* pOS, const uint16_t* value, size_type count, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
	{
		while(count--)
		{
			const uint16_t n = SwizzleUint16(*value++);

			if(!pOS->Write( &n, sizeof( n )))
				return false;
		}
	}
	else
	{
		if(!pOS->Write(value, count * sizeof(*value)))
			return false;
	}

	return true;
}

EAIO_API bool EA::IO::WriteInt16(IStream* pOS, int16_t value, Endian endianDestination)
{
   return WriteUint16(pOS, (uint16_t)value, endianDestination);
}

EAIO_API bool EA::IO::WriteInt16(IStream* pOS, const int16_t* value, size_type count, Endian endianDestination)
{
	return WriteUint16(pOS, (uint16_t*)value, count, endianDestination);
}

EAIO_API bool EA::IO::WriteUint32(IStream* pOS, uint32_t value, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
		value = SwizzleUint32(value);

	return pOS->Write(&value, sizeof(value));
}

EAIO_API bool EA::IO::WriteUint32(IStream* pOS, const uint32_t* value, size_type count, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
	{
		while(count--)
		{
			const uint32_t n = SwizzleUint32(*value++);

			if(!pOS->Write(&n, sizeof(n)))
				return false;
		}
	}
	else
	{
		if(!pOS->Write(value, count * sizeof(*value)))
			return false;
	}

	return true;
}

EAIO_API bool EA::IO::WriteInt32(IStream* pOS, int32_t value, Endian endianDestination)
{
   return WriteUint32(pOS, (uint32_t)value, endianDestination);
}

EAIO_API bool EA::IO::WriteInt32(IStream* pOS, const int32_t* value, size_type count, Endian endianDestination)
{
	return WriteUint32(pOS, (uint32_t*)value, count, endianDestination);
}

EAIO_API bool EA::IO::WriteUint64(IStream* pOS, uint64_t value, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
		value = SwizzleUint64(value);

	return pOS->Write(&value, sizeof(value));
}

EAIO_API bool EA::IO::WriteUint64(IStream* pOS, const uint64_t* value, size_type count, Endian endianDestination)
{
	if(endianDestination != kEndianLocal)
	{
		while(count--)
		{
			const uint64_t n = SwizzleUint64(*value++);

			if(!pOS->Write(&n, sizeof(n)))
				return false;
		}
	}
	else
	{
		if(!pOS->Write(value, count * sizeof(*value)))
			return false;
	}

	return true;
}

EAIO_API bool EA::IO::WriteInt64(IStream* pOS, int64_t value, Endian endianDestination)
{
   return WriteUint64(pOS, (uint64_t)value, endianDestination);
}

EAIO_API bool EA::IO::WriteInt64(IStream* pOS, const int64_t* value, size_type count, Endian endianDestination)
{
	return WriteUint64(pOS, (uint64_t*)value, count, endianDestination);
}

//EAIO_API bool EA::IO::WriteUint128(IStream* pOS, uint128_t value, Endian endianDestination)
//{
//    if(endianDestination != kEndianLocal)
//       value = SwizzleUint128(value);
//    return pOS->Write(&value, sizeof(value));
//

//EAIO_API bool EA::IO::WriteInt128(IStream* pOS, int128_t value, Endian endianDestination)
//{
//    return WriteUint128(pOS, (uint128_t)value, endianDestination);
//}

EAIO_API bool EA::IO::WriteFloat(IStream* pOS, float value, Endian endianDestination)
{
	return WriteFloat(pOS, &value, 1, endianDestination);
}

EAIO_API bool EA::IO::WriteFloat(IStream* pOS, const float* value, size_type count, Endian endianDestination)
{
	return WriteUint32(pOS, (const uint32_t*)(const char*)value, count, endianDestination);
}

EAIO_API bool EA::IO::WriteDouble(IStream* pOS, double value, Endian endianDestination)
{
	return WriteDouble(pOS, &value, 1, endianDestination);
}

EAIO_API bool EA::IO::WriteDouble(IStream* pOS, const double* value, size_type count, Endian endianDestination)
{
	return WriteUint64(pOS, (const uint64_t*)(const char*)value, count, endianDestination);
}

////////////////////////////////
// WriteString
////////////////////////////////

EAIO_API bool EA::IO::WriteString(IStream* pOS, const char* pBuffer, size_t nCount, Endian endianSource)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{
		nCount = 0;

		// For maximal portability and modularity, we invent our own strlen function here.
		const char* pCurrent = pBuffer;
		while(*pCurrent++)
			++nCount;
	}

	// Embed the string's length at the nCount of the buffer.
	bResult = WriteUint32(pOS, (uint32_t)nCount, endianSource);

	if(bResult && nCount)
		bResult = pOS->Write(pBuffer, nCount * sizeof(char));

	return bResult;
}

EAIO_API bool EA::IO::WriteString(IStream* pOS, const char16_t* pBuffer, size_t nCount, Endian endianSource)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{
		nCount = 0;

		// For maximal portability and modularity, we invent our own strlen function here.
		const char16_t* pCurrent = pBuffer;
		while(*pCurrent++)
			++nCount;
	}

	// Embed the string's length at the beginning of the buffer.
	bResult = WriteUint32(pOS, (uint32_t)nCount, endianSource);

	if(bResult && nCount)
		bResult = WriteUint16(pOS, (const uint16_t*)pBuffer, nCount, endianSource);

	return bResult;
}

EAIO_API bool EA::IO::WriteString(IStream* pOS, const char32_t* pBuffer, size_t nCount, Endian endianSource)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{
		nCount = 0;

		// For maximal portability and modularity, we invent our own strlen function here.
		const char32_t* pCurrent = pBuffer;
		while(*pCurrent++)
			++nCount;
	}

	// Embed the string's length at the beginning of the buffer.
	bResult = WriteUint32(pOS, (uint32_t)nCount, endianSource);

	if(bResult && nCount)
		bResult = WriteUint32(pOS, (const uint32_t*)pBuffer, nCount, endianSource);

	return bResult;
}

////////////////////////////////
// WriteLine
////////////////////////////////

EAIO_API bool EA::IO::WriteLine(IStream* pOS, const char* pLine, size_type nCount, LineEnd lineEndToUse)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{  
		nCount = 0;

		// For maximal portability and modularity, we invent our own strlen function here.
		const char* pCurrent = pLine;
		while(*pCurrent++)
			++nCount;
	}

	if(nCount)
		bResult = pOS->Write(pLine, nCount * sizeof(char));

	if(bResult)
	{
		if(lineEndToUse == kLineEndAuto)
		{
			if(!nCount || ((pLine[nCount - 1] != '\n') && (pLine[nCount - 1] != '\r')))
				lineEndToUse = kLineEndNewline;
		}

		if(lineEndToUse == kLineEndWindows)
		{
			const char terminator[2]= { '\r', '\n' };
			bResult = pOS->Write(terminator, sizeof(terminator));

		}
		else if(lineEndToUse == kLineEndNewline)
		{
			const char terminator[1]= { '\n' };
			bResult = pOS->Write(terminator, sizeof(terminator));
		}
	}

	return bResult;
}

EAIO_API bool EA::IO::WriteLine(IStream* pOS, const char16_t* pLine, size_type nCount, LineEnd lineEndToUse, Endian endianDestination)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{
		nCount = 0;

		// For maximial portability and modularity, we invent our own strlen function here for char16_t.
		const char16_t* pCurrent = pLine;
		while(*pCurrent++)
			++nCount;
	}

	if(nCount)
		bResult = WriteUint16(pOS, (const uint16_t*)pLine, nCount, endianDestination);

	if(bResult)
	{
		if(lineEndToUse == kLineEndAuto)
		{
			if(!nCount || ((pLine[nCount - 1] != '\n') && (pLine[nCount - 1] != '\r')))
				lineEndToUse = kLineEndNewline;
		}

		if(lineEndToUse == kLineEndWindows)
		{
			const uint16_t terminator[2]= { '\r', '\n' };
			bResult = WriteUint16(pOS, terminator, 2, endianDestination);

		}
		else if(lineEndToUse == kLineEndNewline)
		{
			const uint16_t terminator[1]= { '\n' };
			bResult = WriteUint16(pOS, terminator, endianDestination);
		}
	}

	return bResult;
}

EAIO_API bool EA::IO::WriteLine(IStream* pOS, const char32_t* pLine, size_type nCount, LineEnd lineEndToUse, Endian endianDestination)
{
	bool bResult(true);

	if(nCount == kLengthNull)
	{
		nCount = 0;

		// For maximial portability and modularity, we invent our own strlen function here for char32_t.
		const char32_t* pCurrent = pLine;
		while(*pCurrent++)
			++nCount;
	}

	if(nCount)
		bResult = WriteUint32(pOS, (const uint32_t*)pLine, nCount, endianDestination);

	if(bResult)
	{
		if(lineEndToUse == kLineEndAuto)
		{
			if(!nCount || ((pLine[nCount - 1] != '\n') && (pLine[nCount - 1] != '\r')))
				lineEndToUse = kLineEndNewline;
		}

		if(lineEndToUse == kLineEndWindows)
		{
			const uint32_t terminator[2]= { '\r', '\n' };
			bResult = WriteUint32(pOS, terminator, 2, endianDestination);

		}
		else if(lineEndToUse == kLineEndNewline)
		{
			const uint32_t terminator[1]= { '\n' };
			bResult = WriteUint32(pOS, terminator, endianDestination);
		}
	}

	return bResult;
}

EAIO_API void EA::IO::EAStreamAdapterAssertionFailure()
{
	EA_FAIL_MSG("EAIO EAStreamAdapter assertion failure!");
}

/////////////////////////////////////////////////////////////////////////////
// FnEncode.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
// Created by Alex Liberman and Talin
//
// Character transcoding function for filenames.
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/FnEncode.h>
#include <EAStdC/EAString.h>
#include EA_ASSERT_HEADER

namespace EA
{
	namespace IO
	{
		EAIO_API uint32_t ConvertPath(Path::PathString8& dstPath8, const char16_t* pSrcPath16)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char*)NULL, pSrcPath16, 0);
			dstPath8.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath8[0], pSrcPath16, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		EAIO_API uint32_t ConvertPath(Path::PathString16& dstPath16, const char* pSrcPath8)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char16_t*)NULL, pSrcPath8, 0);
			dstPath16.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath16[0], pSrcPath8, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		EAIO_API uint32_t ConvertPath(Path::PathString8& dstPath8, const char32_t* pSrcPath32)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char*)NULL, pSrcPath32, 0);
			dstPath8.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath8[0], pSrcPath32, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		EAIO_API uint32_t ConvertPath(Path::PathString32& dstPath32, const char* pSrcPath8)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char32_t*)NULL, pSrcPath8, 0);
			dstPath32.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath32[0], pSrcPath8, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		EAIO_API uint32_t ConvertPath(Path::PathString16& dstPath16, const char32_t* pSrcPath32)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char16_t*)NULL, pSrcPath32, 0);
			dstPath16.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath16[0], pSrcPath32, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		EAIO_API uint32_t ConvertPath(Path::PathString32& dstPath32, const char16_t* pSrcPath16)
		{
			const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char32_t*)NULL, pSrcPath16, 0);
			dstPath32.resize(nCharsNeeded);
			return (uint32_t)EA::StdC::Strlcpy(&dstPath32[0], pSrcPath16, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
		}

		#if EA_WCHAR_UNIQUE
			EAIO_API uint32_t ConvertPath(Path::PathString8& dstPath8, const wchar_t* pSrcPathW)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char*)NULL, pSrcPathW, 0);
				dstPath8.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPath8[0], pSrcPathW, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}

			EAIO_API uint32_t ConvertPath(Path::PathString16& dstPath16, const wchar_t* pSrcPathW)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char16_t*)NULL, pSrcPathW, 0);
				dstPath16.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPath16[0], pSrcPathW, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}

			EAIO_API uint32_t ConvertPath(Path::PathString32& dstPath32, const wchar_t* pSrcPathW)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((char32_t*)NULL, pSrcPathW, 0);
				dstPath32.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPath32[0], pSrcPathW, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}

			EAIO_API uint32_t ConvertPath(Path::PathStringW& dstPathW, const char* pSrcPath8)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((wchar_t*)NULL, pSrcPath8, 0);
				dstPathW.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPathW[0], pSrcPath8, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}

			EAIO_API uint32_t ConvertPath(Path::PathStringW& dstPathW, const char16_t* pSrcPath16)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((wchar_t*)NULL, pSrcPath16, 0);
				dstPathW.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPathW[0], pSrcPath16, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}
			
			EAIO_API uint32_t ConvertPath(Path::PathStringW& dstPathW, const char32_t* pSrcPath32)
			{
				const uint32_t nCharsNeeded = (uint32_t)EA::StdC::Strlcpy((wchar_t*)NULL, pSrcPath32, 0);
				dstPathW.resize(nCharsNeeded);
				return (uint32_t)EA::StdC::Strlcpy(&dstPathW[0], pSrcPath32, nCharsNeeded + 1); // (EASTL factors-in a hidden + 1 for NULL terminator)
			}
		#endif

		EAIO_API bool StrEq(const char16_t* str1, const char16_t* str2)
		{
			while (*str1 == *str2)
			{
				if (*str1 == 0)
					return true;
				str1++;
				str2++;
			}
			return false;
		}

		EAIO_API bool StrEq(const char32_t* str1, const char32_t* str2)
		{
			while (*str1 == *str2)
			{
				if (*str1 == 0)
					return true;
				str1++;
				str2++;
			}
			return false;
		}

		#if EA_WCHAR_UNIQUE
			EAIO_API bool StrEq(const wchar_t* str1, const wchar_t* str2)
			{
				while (*str1 == *str2)
				{
					if (*str1 == 0)
						return true;
					str1++;
					str2++;
				}
				return false;
			}
		#endif

		///////////////////////////////////////////////////////////////
		// Deprecated -- Use the above functions and EAStdC instead. //
		///////////////////////////////////////////////////////////////

		EAIO_API size_t   StrlcpyUTF16ToUTF8(char* pDest, size_t nDestLength, const char16_t* pSrc, size_t nSrcLength)
			{ return EA::StdC::Strlcpy(pDest, pSrc, nDestLength, nSrcLength); }
		EAIO_API size_t   StrlcpyUTF8ToUTF16(char16_t* pDest, size_t nDestLength, const char* pSrc, size_t nSrcLength)
			{ return EA::StdC::Strlcpy(pDest, pSrc, nDestLength, nSrcLength); }
		EAIO_API uint32_t ConvertPathUTF8ToUTF16(Path::PathString16& dstPath16, const char* pSrcPath8)
			{ return ConvertPath(dstPath16, pSrcPath8); }
		EAIO_API uint32_t ConvertPathUTF16ToUTF8(Path::PathString8& dstPath8, const char16_t* pSrcPath16)
			{ return ConvertPath(dstPath8, pSrcPath16); }
		EAIO_API bool     StrEq16(const char16_t* str1, const char16_t* str2)
			{ return StrEq(str1, str2); }
		EAIO_API size_t   EAIOStrlen8(const char* str)
			{ return EA::StdC::Strlen(str); }
		EAIO_API size_t   EAIOStrlen16(const char16_t* str)
			{ return EA::StdC::Strlen(str); }
		EAIO_API size_t   EAIOStrlcpy8(char* pDestination, const char* pSource, size_t nDestCapacity)
			{ return EA::StdC::Strlcpy(pDestination, pSource, nDestCapacity); }
		EAIO_API size_t   EAIOStrlcpy16(char16_t* pDestination, const char16_t* pSource, size_t nDestCapacity)
			{ return EA::StdC::Strlcpy(pDestination, pSource, nDestCapacity); }
		EAIO_API size_t   EAIOStrlcat16(char16_t* pDestination, const char16_t* pSource, size_t nDestCapacity)
			{ return EA::StdC::Strlcpy(pDestination, pSource, nDestCapacity); }

	} // namespace IO

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// Allocator.cpp
// 
// Copyright (c) 2007 Criterion Software Limited and its licensors. All Rights Reserved.
// Created by Paul Pedriana
///////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/Allocator.h>
#include <coreallocator/icoreallocator_interface.h>

namespace EA
{
namespace IO
{

EA::Allocator::ICoreAllocator* gpCoreAllocator = NULL;

EAIO_API Allocator::ICoreAllocator* GetAllocator()
{
	#if EAIO_DEFAULT_ALLOCATOR_ENABLED
		if(!gpCoreAllocator)
			gpCoreAllocator = EA::Allocator::ICoreAllocator::GetDefaultAllocator();
	#endif

	return gpCoreAllocator;
}

EAIO_API void SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
	gpCoreAllocator = pCoreAllocator;
}

} // namespace IO

} // namespace EA

/////////////////////////////////////////////////////////////////////////////
// EAStreamMemory.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
// Written by Paul Pedriana
//
// Implements a IO stream that reads and writes to a block of memory.
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAStreamMemory.h>
#include <EAIO/PathString.h>
#include EA_ASSERT_HEADER
#include <limits.h>

///////////////////////////////////////////////////////////////////////////////
// SharedPointer
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// MemoryStream
///////////////////////////////////////////////////////////////////////////////

float EA::IO::MemoryStream::GetOption(Options option) const
{
	switch (option)
	{
		case kOptionResizeEnabled:
			return mbResizeEnabled ? 1.f : 0.f;

		case kOptionResizeFactor:
			return mfResizeFactor;

		case kOptionResizeIncrement:
			return (float)mnResizeIncrement;

		case kOptionResizeMaximum:
			return (float)mnResizeMax;

		//case kOptionClearNewMemory:
		//    return mbClearNewMemory ? 1.f : 0.f;

		case kOptionNone:
		default:
			break;
	}

	return 0.f;
}

EA::IO::off_type EA::IO::MemoryStream::GetPosition(PositionType positionType) const
{
	// We have a small problem here: off_type is signed while mnPosition is 
	// unsigned but of equal size to off_type. Thus, if mnPosition is of a 
	// high enough value then the return value can be negative. 

	switch(positionType)
	{
		case kPositionTypeBegin:
			return (off_type)mnPosition;

		case kPositionTypeEnd:
			return (off_type)(mnPosition - mnSize);

		case kPositionTypeCurrent:
		default:
			break;
	}

	return 0; // For kPositionTypeCurrent the result is always zero for a 'get' operation.
}

/////////////////////////////////////////////////////////////////////////////
// EAStreamFixedMemory.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
// Written by Talin
// Based on EAStreamMemory.h by Paul Pedriana.
//
// Implements a IO stream that reads from a fixed-length block of memory.
/////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAStreamFixedMemory.h>
#include <string.h>
#include EA_ASSERT_HEADER

///////////////////////////////////////////////////////////////////////////////
// FixedMemoryStream
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
EA::IO::off_type EA::IO::FixedMemoryStream::GetPosition( PositionType positionType ) const
{
	switch(positionType)
	{
		case kPositionTypeBegin:
			return (off_type)mnPosition;

		case kPositionTypeEnd:
			return (off_type)(mnPosition - mnSize);

		case kPositionTypeCurrent:
		default:
			break;
	}

	return 0; // For kPositionTypeCurrent the result is always zero for a 'get' operation.
}

///////////////////////////////////////////////////////////////////////////////
// EAFileNotification.cpp
//
// Copyright (c) 2007 Maxis, Inc. -- All Rights Reserved World Wide.
// Created and maintained by Paul Pedriana, Maxis
//
// Implements automatic notifications of changes in the file system.
///////////////////////////////////////////////////////////////////////////////

#include <EAIO/internal/Config.h>
#include <EAIO/EAFileNotification.h>
#include <EAIO/PathString.h>
#include <EAIO/FnEncode.h>
#include <EAStdC/EAString.h>
#include EA_ASSERT_HEADER

#if defined(EA_TRACE_ENABLED) && EA_TRACE_ENABLED
	// #include <EATrace/EATrace.h>
	// This file uses EATrace, but we don't have build file support for it yet since the build file
	// needs to be updated to read a global configuration option which brings in a dependency on 
	// the EATrace package. For the time being we disable EATrace usage in this file.
	#undef  EA_TRACE_ENABLED
	#define EA_TRACE_ENABLED 0
#endif

///////////////////////////////////////////////////////////////////////////////
// Windows implementation
//

#include <EAIO/EAFileDirectory.h>
#include <EAIO/EAFileUtil.h>

	#include <sys/stat.h>
	#include <sys/types.h>
	#include <time.h>

namespace EA{

namespace IO{

} // namespace EA

} // namespace IO

