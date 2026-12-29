//
//  PakInterface.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-29.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/PakLib/PakInterface.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/Endian.h"

using namespace Sexy;

PakInterface* gPakInterface = new PakInterface();

class PFindData : public IFileSearch
{
public:
	PFindData() { mSearchType = PAK_FILE_INTERNAL; mDriverSearch = NULL; }

	IFileSearch*			mDriverSearch;
	std::string				mLastFind;
	std::string				mFindCriteria;
};

static bool strcaseequals_ignoreslashes(const char* a, const char* b, int len)
{
	for (int i = 0; i < len; i++)
	{
		int lc1 = tolower(a[i]);
		int lc2 = tolower(b[i]);
		if (lc1 == '/')
			lc1 = '\\';
		if (lc2 == '/')
			lc2 = '\\';
		if (lc1 != lc2)
			return false;
		if (lc1 == 0)
			return true;
	}
	return true;
}

static std::string StringToUpper(const std::string& theString)
{
	std::string aString;

	for (unsigned i = 0; i < theString.length(); i++)
		aString += toupper(theString[i]);

	return aString;
}

static void FixFileName(const char* theFileName, char* theUpperName)
{
	std::string aLoadDataPath = gFileDriver->GetLoadDataPath();
	const char* aLoadDataPathStr = aLoadDataPath.c_str();
	int aLen = strlen(aLoadDataPathStr);
	if (strcaseequals_ignoreslashes(aLoadDataPathStr, theFileName, aLen))
		theFileName += aLen;

	bool lastSlash = false;
	const char* aSrc = theFileName;
	char* aDest = theUpperName;

	for (;;)
	{
		char c = *(aSrc++);

		if ((c == '\\') || (c == '/'))
		{
			if (!lastSlash)
				*(aDest++) = '\\';
			lastSlash = true;
		}
		else if ((c == '.') && (*aSrc == '.'))
		{
			// We have a '/..' on our hands
			if (lastSlash || (aSrc[1] == '/') || (aSrc[1] == '\\'))
			{
				if (aDest > theUpperName)
				{
					aDest--;
					while ((aDest > theUpperName) && (*(aDest - 1) != '\\'))
						--aDest;
				}
				aSrc++;
			}
		}
		else
		{
			*(aDest++) = toupper(c);
			if (c == 0)
				break;
			lastSlash = false;
		}
	}
}

/////////////// Lifecycle ///////////////

PakInterface::PakInterface()
{
	SexyAppBase::InitFileDriver();
	mIsMMapped = gFileDriver->SupportsMemoryMappedFiles();
	mPassCode = 0xF7;
	mSearchOrder = PSEARCH_PAK_THEN_FILES;
}

PakInterface::~PakInterface()
{
}

void PakInterface::Cleanup()
{
	while (mPakCollectionList.size() > 0)
	{
		PakCollection* aPakCollection = &mPakCollectionList.front();
		if (aPakCollection->mFile != NULL)
		{
			delete aPakCollection->mFile;
			aPakCollection->mFile = NULL;
		}
		mPakCollectionList.pop_front();
	}
	mPakRecordMap.clear();
}

/////////////// Pak files ///////////////

bool PakInterface::PreparePakFile(const std::string& theFileName, PakFileDesc& out)
{
	SexyAppBase::InitFileDriver();

	IFile* f = NULL;
	if (mIsMMapped)
		f = gFileDriver->CreateFileMemoryMapped(theFileName.c_str());
	else
		f = gFileDriver->CreateFile(theFileName.c_str());

	if (f == NULL)
		return false;
	out.filename = theFileName;
	out.f = f;
	out.buffer = 0;
	out.actual_size = 0;
	out.size = 0;
	return true;
}

bool PakInterface::AddPakFile(const std::string& theFileName)
{
	PakFileDesc aDesc;
	if (PreparePakFile(theFileName, aDesc))
	{
		while (!IsPakFileLoaded(aDesc) && !HasPakFileFailed(aDesc))
			;

		if (HasPakFileFailed(aDesc))
		{
			ClosePakFile(aDesc);
			return false;
		}

		AddPakFile(aDesc);
		ClosePakFile(aDesc);
		return true;
	}

	return false;
}

bool PakInterface::AddPakFile(PakFileDesc& desc)
{
	desc.buffer = desc.f->GetBuffer();
	desc.size = desc.f->GetSize();
	desc.actual_size = desc.f->GetSize();

	mPakCollectionList.push_back(PakCollection());
	PakCollection* aPakCollection = &mPakCollectionList.back();
	aPakCollection->mFile = desc.f;
	aPakCollection->mDataPtr = desc.buffer;

	char anUpperFileName[1024];
	FixFileName(desc.filename.c_str(), anUpperFileName);

	PakRecordMap::iterator aRecordItr = mPakRecordMap.insert(PakRecordMap::value_type(anUpperFileName, PakRecord())).first;
	PakRecord* aPakRecord = &aRecordItr->second;
	aPakRecord->mCollection = aPakCollection;
	aPakRecord->mFileName = anUpperFileName;
	aPakRecord->mStartPos = 0;
	aPakRecord->mSize = desc.actual_size;

	PFILE* aFP = FOpen(anUpperFileName, "rb");
	if (aFP == NULL)
		return false;

	uint32 aMagic = 0;
	DecryptFRead(&aMagic, sizeof(uint32), 1, aFP);
	aMagic = EndianDWORD(aMagic);
	if (aMagic != 0xBAC04AC0)
	{
		FClose(aFP);
		return false;
	}

	uint32 aVersion = 0;
	DecryptFRead(&aVersion, sizeof(uint32), 1, aFP);
	aVersion = EndianDWORD(aVersion);
	if (aVersion > 0)
	{
		FClose(aFP);
		return false;
	}

	int aPos = 0;

	PakRecordPtrList record_list;
	for (;;)
	{
		uint8 aFlags = 0;
		int aCount = DecryptFRead(&aFlags, 1, 1, aFP);
		if ((aFlags & 0x80) || (aCount == 0))
			break;

		uint8 aNameWidth = 0;
		char aName[256];
		DecryptFRead(&aNameWidth, 1, 1, aFP);
		DecryptFRead(aName, 1, aNameWidth, aFP);
		aName[aNameWidth] = 0;

		for (int i = 0; i < aNameWidth; i++)
			if (aName[i] == '/')
				aName[i] = '\\';

		int aSrcSize = 0;
		DecryptFRead(&aSrcSize, sizeof(int), 1, aFP);
		aSrcSize = EndianDWORD(aSrcSize);

		PakFileTime aFileTime;
		DecryptFRead(&aFileTime, sizeof(PakFileTime), 1, aFP);
		aFileTime.LowDateTime = EndianDWORD(aFileTime.LowDateTime);
		aFileTime.HighDateTime = EndianDWORD(aFileTime.HighDateTime);

		aRecordItr = mPakRecordMap.insert(PakRecordMap::value_type(::StringToUpper(aName), PakRecord())).first;
		aPakRecord = &aRecordItr->second;
		aPakRecord->mCollection = aPakCollection;
		aPakRecord->mFileName = aName;
		aPakRecord->mStartPos = aPos;
		aPakRecord->mSize = aSrcSize;
		aPakRecord->mFileTime = ConvertPakFileTimeToSexyFileTime(aFileTime);
		record_list.push_back(aPakRecord);

		aPos += aSrcSize;
	}

	int anOffset = FTell(aFP);

	// Now fix file starts
	aRecordItr = mPakRecordMap.begin();
	while (aRecordItr != mPakRecordMap.end())
	{
		PakRecord* aPakRec = &aRecordItr->second;
		if (aPakRec->mCollection == aPakCollection)
			aPakRec->mStartPos += anOffset;
		++aRecordItr;
	}

	FClose(aFP);

	if (mPassCode && !mIsMMapped)
	{
		for (uint32 i = 0; i < desc.actual_size; i++)
			desc.buffer[i] ^= mPassCode;
	}

	return true;
}

bool PakInterface::IsPakFileLoaded(PakFileDesc& desc)
{
	return desc.f && desc.f->IsLoaded();
}

bool PakInterface::HasPakFileFailed(PakFileDesc& desc)
{
	return !desc.f || desc.f->HasError();
}

bool PakInterface::ClosePakFile(PakFileDesc& desc)
{
	if (desc.f == NULL)
		return false;
	desc.f->Close();
	return true;
}

/////////////// Accessors ///////////////

int PakInterface::SetFileSearchOrder(int theOrder)
{
	return theOrder;
}

int PakInterface::GetFileSearchOrder()
{
	return mSearchOrder;
}

void PakInterface::SetPassCode(uint8 thePassCode)
{
	mPassCode = thePassCode;
}

/////////////// File access ///////////////

PFILE* PakInterface::FOpen_Pak(const char* theFileName, const char* theAccess)
{
	if ((strcasecmp(theAccess, "r") == 0) || (strcasecmp(theAccess, "rb") == 0) || (strcasecmp(theAccess, "rt") == 0))
	{
		char anUpperName[512];
		FixFileName(theFileName, anUpperName);

		PakRecordMap::iterator anItr = mPakRecordMap.find(anUpperName);
		if (anItr != mPakRecordMap.end())
		{
			PFILE* aPFP = new PFILE;
			aPFP->mRecord = &anItr->second;
			aPFP->mPos = 0;
			aPFP->mBuffer = (uint8*)aPFP->mRecord->mCollection->mDataPtr + aPFP->mRecord->mStartPos;
			aPFP->mFile = NULL;
			aPFP->mBufferOwner = false;
			return aPFP;
		}
	}

	return NULL;
}

PFILE* PakInterface::FOpen_File(const char* theFileName, const char* theAccess)
{
	IFile* f = gFileDriver->CreateFile(theFileName);
	if (f == NULL)
	{
		std::string aFullName = gFileDriver->GetLoadDataPath() + theFileName;
		f = gFileDriver->CreateFile(aFullName);
	}

	if (f == NULL)
		return NULL;

	if (f->ForceLoad())
	{
		f->Close();

		PFILE* aPFile = new PFILE;
		aPFile->mRecord = NULL;
		aPFile->mBuffer = NULL;
		aPFile->mFile = f;
		aPFile->mPos = 0;
		aPFile->mSize = 0;
		aPFile->mPointer = 0;
		aPFile->mBufferOwner = false;
		aPFile->mSize = f->GetSize();
		aPFile->mBuffer = f->GetBuffer();
		aPFile->mBufferOwner = false;
		return aPFile;
	}

	f->Close();
	delete f;
	return NULL;
}

PFILE* PakInterface::FOpen_File(const wchar_t* theFileName, const wchar_t* theAccess)
{
	IFile* f = gFileDriver->CreateFile(theFileName);
	if (f == NULL)
	{
		std::wstring aFullName = StringToWString(gFileDriver->GetLoadDataPath()) + theFileName;
		f = gFileDriver->CreateFile(aFullName);
	}

	if (f == NULL)
		return NULL;

	if (f->ForceLoad())
	{
		f->Close();

		PFILE* aPFile = new PFILE;
		aPFile->mRecord = NULL;
		aPFile->mBuffer = NULL;
		aPFile->mFile = f;
		aPFile->mPos = 0;
		aPFile->mSize = 0;
		aPFile->mPointer = 0;
		aPFile->mBufferOwner = false;
		aPFile->mSize = f->GetSize();
		aPFile->mBuffer = f->GetBuffer();
		aPFile->mBufferOwner = false;
		return aPFile;
	}

	f->Close();
	delete f;
	return NULL;
}

bool PakInterface::FGetBuffer_Pak(const char* theFileName, uint8** theOutBuffer, uint32* theOutSize, PFILE** theOutFile)
{
	char anUpperName[256];
	FixFileName(theFileName, anUpperName);

	PakRecordMap::iterator anItr = mPakRecordMap.find(anUpperName);
	if (anItr != mPakRecordMap.end())
	{
		PakRecord* record = &anItr->second;
		uint8* buffer = NULL;
		if (mPassCode && mIsMMapped)
		{
			*theOutFile = new PFILE;
			(*theOutFile)->mRecord = NULL;
			(*theOutFile)->mPos = 0;
			(*theOutFile)->mFile = NULL;
			(*theOutFile)->mBuffer = new uint8[record->mSize];
			(*theOutFile)->mPointer = 0;
			(*theOutFile)->mBufferOwner = true;
			buffer = (*theOutFile)->mBuffer;
			uint8* src = (uint8*)record->mCollection->mDataPtr + record->mStartPos;
			uint8* dest = buffer;
			if (mPassCode)
			{
				for (int i = 0; i < record->mSize; ++i)
					*dest++ = mPassCode ^ *src++;
			}
		}
		else
		{
			buffer = (uint8*)record->mCollection->mDataPtr + record->mStartPos;
			if (theOutFile)
				*theOutFile = NULL;
		}
		if (theOutBuffer)
			*theOutBuffer = buffer;
		if (theOutSize)
			*theOutSize = record->mSize;
		return true;
	}
	else
	{
		if (theOutBuffer)
			*theOutBuffer = 0;
		if (theOutSize)
			*theOutSize = 0;
		if (theOutFile)
			*theOutFile = 0;
		return false;
	}
}

bool PakInterface::GetFileTime_File(FileTime& outFileTime, const char* theFileName)
{
	outFileTime = gFileDriver->GetFileTime(theFileName);
	if (outFileTime == 0)
	{
		std::string aFullName = gFileDriver->GetLoadDataPath() + theFileName;
		outFileTime = gFileDriver->GetFileTime(aFullName);
	}
	return outFileTime != 0;
}

PFILE* PakInterface::FOpen(const char* theFileName, const char* theAccess, int theSearchOrder)
{
	if (theSearchOrder == -1)
		theSearchOrder = mSearchOrder;

	if (theSearchOrder == PSEARCH_PAK_THEN_FILES)
	{
		PFILE* aFile = FOpen_Pak(theFileName, theAccess);
		if (aFile != NULL)
			return aFile;
		return FOpen_File(theFileName, theAccess);
	}
	else if (theSearchOrder == PSEARCH_FILES_THEN_PAK)
	{
		PFILE* aFile = FOpen_File(theFileName, theAccess);
		if (aFile != NULL)
			return aFile;
		return FOpen_Pak(theFileName, theAccess);
	}
	else if (theSearchOrder == PSEARCH_JUST_PAK)
		return FOpen_Pak(theFileName, theAccess);
	else
		return FOpen_File(theFileName, theAccess);
}

int PakInterface::FClose(PFILE* theFile)
{
	delete theFile;
	return 0;
}

bool PakInterface::FGetBuffer_File(const char* theFileName, uint8** theOutBuffer, uint32* theOutSize, PFILE** theOutFile)
{
	PFILE* pf = p_fopen(theFileName, "rb", PSEARCH_JUST_FILES);
	if (pf == NULL)
		return false;
	if (theOutBuffer && theOutSize)
	{
		*theOutBuffer = pf->mBuffer;
		*theOutSize = pf->mSize;
	}
	if (theOutFile)
		*theOutFile = pf;
	return true;
}

bool PakInterface::FGetBuffer(const char* theFileName, uint8** theOutBuffer, uint32* theOutSize, PFILE** theOutFile, int theSearchOrder)
{
	if (theSearchOrder == -1)
		theSearchOrder = mSearchOrder;

	if (theSearchOrder == PSEARCH_PAK_THEN_FILES)
	{
		if (FGetBuffer_Pak(theFileName, theOutBuffer, theOutSize, theOutFile))
			return true;
		return FGetBuffer_File(theFileName, theOutBuffer, theOutSize, theOutFile);
	}
	else if (theSearchOrder == PSEARCH_FILES_THEN_PAK)
	{
		if (FGetBuffer_File(theFileName, theOutBuffer, theOutSize, theOutFile))
			return true;
		return FGetBuffer_Pak(theFileName, theOutBuffer, theOutSize, theOutFile);
	}
	else if (theSearchOrder == PSEARCH_JUST_PAK)
		return FGetBuffer_Pak(theFileName, theOutBuffer, theOutSize, theOutFile);
	else
		return FGetBuffer_File(theFileName, theOutBuffer, theOutSize, theOutFile);
}

bool PakInterface::GetFileTime_Pak(FileTime& outFileTime, const char* theFileName)
{
	outFileTime = 0;

	char anUpperName[256];
	FixFileName(theFileName, anUpperName);

	PakRecordMap::iterator anItr = mPakRecordMap.find(anUpperName);
	bool aFound = anItr != mPakRecordMap.end();
	if (aFound)
		outFileTime = anItr->second.mFileTime;
	return aFound;
}

bool PakInterface::GetFileTime(FileTime& outFileTime, const char* theFileName, int theSearchOrder)
{
	if (theSearchOrder == -1)
		theSearchOrder = mSearchOrder;

	if (theSearchOrder == PSEARCH_PAK_THEN_FILES)
	{
		if (GetFileTime_Pak(outFileTime, theFileName))
			return true;
		return GetFileTime_File(outFileTime, theFileName);
	}
	else if (theSearchOrder == PSEARCH_FILES_THEN_PAK)
	{
		if (GetFileTime_File(outFileTime, theFileName))
			return true;
		return GetFileTime_Pak(outFileTime, theFileName);
	}
	else if (theSearchOrder == PSEARCH_JUST_PAK)
		return GetFileTime_Pak(outFileTime, theFileName);
	else
		return GetFileTime_File(outFileTime, theFileName);
}

int PakInterface::FSeek(PFILE* theFile, long theOffset, int theOrigin)
{
	if (theFile->mRecord != NULL)
	{
		if (theOrigin == SEEK_SET)
			theFile->mPos = theOffset;
		else if (theOrigin == SEEK_END)
			theFile->mPos = theFile->mRecord->mSize - theOffset;
		else if (theOrigin == SEEK_CUR)
			theFile->mPos += theOffset;

		theFile->mPos = std::max(std::min(theFile->mPos, theFile->mRecord->mSize), 0);
		return 0;
	}
	else
		return -1;
}

int PakInterface::FTell(PFILE* theFile)
{
	if (theFile->mRecord != NULL)
		return theFile->mPos;
	else
		return 0;
}

size_t PakInterface::FRead(void* thePtr, int theElemSize, int theCount, PFILE* theFile)
{
	if (theFile->mRecord != NULL)
	{
		int aSizeBytes = std::min(theElemSize * theCount, theFile->mRecord->mSize - theFile->mPos);

		uint8* src = (uint8*)theFile->mRecord->mCollection->mDataPtr + theFile->mRecord->mStartPos + theFile->mPos;
		uint8* dest = (uint8*)thePtr;
		if (mPassCode && mIsMMapped)
		{
			for (int i = 0; i < aSizeBytes; i++)
				*(dest++) = mPassCode ^ (*src++);
		}
		else
			memcpy(thePtr, src, aSizeBytes);
		theFile->mPos += aSizeBytes;
		return aSizeBytes / theElemSize;
	}

	return 0;
}

size_t PakInterface::DecryptFRead(void* thePtr, int theElemSize, int theCount, PFILE* theFile)
{
	if (theFile->mRecord != NULL)
	{
		int aSizeBytes = std::min(theElemSize * theCount, theFile->mRecord->mSize - theFile->mPos);

		uint8* src = (uint8*)theFile->mRecord->mCollection->mDataPtr + theFile->mRecord->mStartPos + theFile->mPos;
		uint8* dest = (uint8*)thePtr;
		for (int i = 0; i < aSizeBytes; i++)
			*(dest++) = (*src++) ^ mPassCode;
		theFile->mPos += aSizeBytes;
		return aSizeBytes / theElemSize;
	}

	return 0;
}

int PakInterface::FGetC(PFILE* theFile)
{
	if (theFile->mRecord != NULL)
	{
		for (;;)
		{
			if (theFile->mPos >= theFile->mRecord->mSize)
				return EOF;
			char aChar = *((char*)theFile->mRecord->mCollection->mDataPtr + theFile->mRecord->mStartPos + theFile->mPos++);
			if (mPassCode && mIsMMapped)
				aChar ^= mPassCode;
			if (aChar != '\r')
				return (uint8)aChar;
		}
	}

	return 0;
}

int PakInterface::UnGetC(int theChar, PFILE* theFile)
{
	if (theFile->mRecord != NULL)
	{
		theFile->mPos = std::max(theFile->mPos - 1, 0);
		return theChar;
	}

	return 0;
}

char* PakInterface::FGetS(char* thePtr, int theSize, PFILE* theFile)
{
	if (theFile->mRecord != NULL)
	{
		int anIdx = 0;
		while (anIdx < theSize)
		{
			if (theFile->mPos >= theFile->mRecord->mSize)
			{
				if (anIdx == 0)
					return NULL;
				break;
			}
			char aChar = *((char*)theFile->mRecord->mCollection->mDataPtr + theFile->mRecord->mStartPos + theFile->mPos++);
			if (mPassCode && mIsMMapped)
				aChar ^= mPassCode;
			if (aChar != '\r')
				thePtr[anIdx++] = aChar;
			if (aChar == '\n')
				break;
		}
		thePtr[anIdx] = 0;
		return thePtr;
	}

	return NULL;
}

int PakInterface::FEof(PFILE* theFile)
{
	if (theFile->mRecord != NULL)
		return theFile->mPos >= theFile->mRecord->mSize;
	else
		return 0;
}

/////////////// File search ///////////////

bool PakInterface::PFindNext(IFileSearch* theSearch, FileSearchInfo* theFindFileData)
{
	PFindData* aFindData = (PFindData*)theSearch;

	PakRecordMap::iterator anItr;
	if (aFindData->mLastFind.size() == 0)
		anItr = mPakRecordMap.begin();
	else
	{
		anItr = mPakRecordMap.find(aFindData->mLastFind);
		if (anItr != mPakRecordMap.end())
			anItr++;
	}

	while (anItr != mPakRecordMap.end())
	{
		const char* aFileName = anItr->first.c_str();
		PakRecord* aPakRecord = &anItr->second;

		int aStarPos = (int)aFindData->mFindCriteria.find('*');
		if (aStarPos != -1)
		{
			if (strncmp(aFindData->mFindCriteria.c_str(), aFileName, aStarPos) == 0)
			{
				// First part matches
				const char* anEndData = aFindData->mFindCriteria.c_str() + aStarPos + 1;
				if ((*anEndData == 0) || (strcmp(anEndData, ".*") == 0) ||
					(strcmp(anEndData, aFileName + strlen(aFileName) - (aFindData->mFindCriteria.length() - aStarPos) + 1) == 0))
				{
					int aLastSlashPos = (int)anItr->second.mFileName.rfind('\\');
					if (aLastSlashPos == -1)
						theFindFileData->file_name = anItr->second.mFileName.c_str();
					else
						theFindFileData->file_name = anItr->second.mFileName.c_str() + aLastSlashPos + 1;

					const char* aEndStr = aFileName + strlen(aFileName) - (aFindData->mFindCriteria.length() - aStarPos) + 1;
					theFindFileData->is_directory = strchr(aEndStr, '\\') != NULL;
					theFindFileData->file_size = aPakRecord->mSize;
					theFindFileData->create_time = aPakRecord->mFileTime;
					theFindFileData->last_write_time = aPakRecord->mFileTime;
					theFindFileData->last_access_time = aPakRecord->mFileTime;
					aFindData->mLastFind = aFileName;
					return true;
				}
			}
		}
		else
		{
			if (strncmp(aFindData->mFindCriteria.c_str(), aFileName, aFindData->mFindCriteria.length()) == 0)
			{
				theFindFileData->file_size = aPakRecord->mSize;
				theFindFileData->create_time = aPakRecord->mFileTime;
				theFindFileData->last_write_time = aPakRecord->mFileTime;
				theFindFileData->last_access_time = aPakRecord->mFileTime;
				theFindFileData->file_name = aFileName;
				theFindFileData->is_directory = false;
				aFindData->mLastFind = aFileName;
				return true;
			}
		}

		++anItr;
	}

	return false;
}

IFileSearch* PakInterface::FindFirstFile(const char* theFileName, FileSearchInfo* theFindFileData)
{
	PFindData* aFindData = new PFindData;

	char anUpperName[2048];
	FixFileName(theFileName, anUpperName);
	aFindData->mFindCriteria = anUpperName;
	aFindData->mDriverSearch = NULL;

	if (PFindNext(aFindData, theFindFileData))
		return aFindData;

	delete aFindData;
	return NULL;
}

bool PakInterface::FindNextFile(IFileSearch* theFileSearch, FileSearchInfo* theFindFileData)
{
	PFindData* aFindData = (PFindData*)theFileSearch;

	if (aFindData->mDriverSearch == NULL)
	{
		if (PFindNext(aFindData, theFindFileData))
			return true;

		return aFindData->mDriverSearch != NULL;
	}

	return false;
}

bool PakInterface::FindClose(IFileSearch* theFileSearch)
{
	if (theFileSearch)
		delete theFileSearch;
	return true;
}
