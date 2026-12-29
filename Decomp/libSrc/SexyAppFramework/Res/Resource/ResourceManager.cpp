//
//  ResourceManager.cpp
//
//  SexyAppFramework, PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-27.
//

#include "ResourceManager.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IAppDriver.h"
#include "SexyAppFramework/ResStreamsManager.h"
#include "SexyAppFramework/SoundBank.h"
#include "SexyAppFramework/SexyTime.h"
#include "SexyAppFramework/DeviceImage.h"
#include "SexyAppFramework/ImageLib/ImageLib.h"
#include "SexyAppFramework/drivers/app/android/JavaInterface.h"

using namespace Sexy;

static std::string sLastNonDelayLoadRSBManifestName;

static std::map<std::string, std::string> sDelayLoadedRSBs;

/////////////// Accessors ///////////////

ResourceGroup* ResourceManager::GetResourceGroupNamed(const RtName& inName)
{
	RtId anId = mResGroupTable->GetIdForAlias(inName);
	RtWeakPtr<ResourceGroup> aGroup(anId);
	return aGroup;
}

const std::string& ResourceManager::GetLastNonDelayLoadRSBManifestName()
{
	return sLastNonDelayLoadRSBManifestName;
}

uint32 ResourceManager::GetDelayLoadedRSBSlotCount()
{
	return mDelayLoadedRSBSlotCount;
}

ResourceGroup* ResourceManager::GetResourceGroupNamed(const std::string& inName)
{
	return GetResourceGroupNamed(StringToWString(inName));
}

/////////////// Logic ///////////////

ResourceGroup* ResourceManager::CreateResourceGroup(const RtName& inName, bool inIsComposite, bool& bExisted)
{
	ResourceGroup* aGroup = GetResourceGroupNamed(inName);
	if (aGroup != NULL)
	{
		bExisted = true;
		return aGroup;
	}

	bExisted = false;
	aGroup = new ResourceGroup();
	aGroup->mManager = this;
	aGroup->mGroupName = inName;
	aGroup->mIsComposite = inIsComposite;
	aGroup->mRtId = RtDb::GetDb()->AllocId(RtDb::SYSTEMTABLE_ResourceGroups, aGroup);
	mResGroupTable->SetIdForAlias(inName, aGroup->mRtId);

	return aGroup;
}

bool ResourceManager::ParseCommonResource(ResourceInfo*& ioRes, ResourceInfoClass* inResType, ResourceGroup* inGroup)
{
	ioRes->mManager = this;

	std::string aPath;
	uint32 aPathCount = 0;
	if (mRtonReader->BeginArray("path", aPathCount))
	{
		for (uint32 i = 0; i < aPathCount; i++)
		{
			if (!aPath.empty())
				aPath += "\\";
			aPath += mRtonReader->ReadString(NULL, "");
		}
		mRtonReader->EndArray();
	}

	if (aPath.empty())
		return Fail("No path specified.");

	ioRes->mFromProgram = false;
	if (aPath[0] == '!')
	{
		ioRes->mPathStorage = aPath;
		ioRes->mPath = ioRes->mPathStorage.c_str();

		if (aPath == "!program")
			ioRes->mFromProgram = true;
	}
	else
	{
		ioRes->mPathStorage = aPath;
		ioRes->mPath = ioRes->mPathStorage.c_str();

		RES_HASH_TYPE aPathHash = RES_HASH_FUNC(Upper(ioRes->mPathStorage).c_str());
		mResFromPathMap[aPathHash] = ioRes;
	}

	std::string anIdAttr = mRtonReader->ReadString("id", "");
	std::string anId = anIdAttr;

	if (anId.empty())
		anId = GetFileName(ioRes->mPath, true);

	if (inGroup->mArtRes != 0)
		anId = StrFormat("%s|%d", anId.c_str(), inGroup->mArtRes);

	if (inGroup->mLocSet != 0)
		anId = StrFormat("%s||%8x", anId.c_str(), inGroup->mLocSet);

	ioRes->mResGroup = inGroup;
	ioRes->mIdStorage = anId;
	ioRes->mId = ioRes->mIdStorage.c_str();
	ioRes->mArtRes = inGroup->mArtRes;
	ioRes->mLocSet = inGroup->mLocSet;

	RES_HASH_TYPE anIdHash = RES_HASH_FUNC(anId.c_str());
	std::pair<ResourceInfoClass::ResMap::iterator, bool> aResult = inResType->mResMap.insert(std::pair<const RES_HASH_TYPE, ResourceInfo*>(anIdHash, ioRes));
	if (!aResult.second)
	{
		std::string anError = StrFormat("Resource already defined: %s", aPath.c_str());
		delete ioRes;
		return Fail(anError);
	}

	inGroup->mResInfoVector.push_back(ioRes);
	return true;
}

bool ResourceManager::Fail(const std::string& theErrorText)
{
	OutputDebugStrF(theErrorText.c_str());
	if (mError.empty())
	{
		mError = theErrorText;
		if (mError.empty())
			mError = "Unknown error";
	}
	return false;
}

void ResourceManager::InitDelayLoadedRSBSlotCount()
{
	mDelayLoadedRSBSlotCount = GetAllDelayLoadedRSBSlotCount();
}

void ResourceManager::InitResourceGen(const ResGenInfo& theInfo)
{
	mResGenInfo = theInfo;
}

bool ResourceManager::IsDelayLoadRSB(const std::string& inRSBFileName)
{
	std::map<std::string, std::string>::iterator it;
	for (it = sDelayLoadedRSBs.begin(); it != sDelayLoadedRSBs.end(); ++it)
	{
		if (it->second == inRSBFileName)
			return true;
	}
	return false;
}

uint32 ResourceManager::GetAllDelayLoadedRSBSlotCount()
{
	uint32 aCount = 0;
	std::map<std::string, std::string>::iterator it;
	for (it = sDelayLoadedRSBs.begin(); it != sDelayLoadedRSBs.end(); ++it)
		aCount += ReadResourceFileSlotCount(it->second);
	return aCount;
}

void ResourceManager::ShowResourceError(bool doExit)
{
	OutputDebugStrF(GetErrorText().c_str());
	gSexyAppBase->Popup(GetErrorText());
	if (doExit && gSexyAppBase->mAppDriver)
		gSexyAppBase->mAppDriver->DoExit(0);
}

std::string ResourceManager::GetLocaleFolder(bool addTrailingSlash)
{
	if (mCurLocSet == 0)
		return "";

	std::string aFolder = StrFormat("locales/%c%c-%c%c", mCurLocSet >> 24, (mCurLocSet >> 16) & 0xff, (mCurLocSet >> 8) & 0xff, mCurLocSet & 0xff);
	if (addTrailingSlash)
		aFolder += '/';
	return aFolder;
}

bool ResourceManager::RemoveAllDelayLoadedRSBConfigFiles()
{
	bool aResult = false;
	std::map<std::string, std::string>::iterator it;
	for (it = sDelayLoadedRSBs.begin(); it != sDelayLoadedRSBs.end(); ++it)
	{
		if (gSexyAppBase->FileExists(it->second))
			aResult = gSexyAppBase->EraseFile(it->second);
	}
	return aResult;
}

void ResourceManager::RegisterResource(RtMixedPtrBase& outId, BaseResource* inRes)
{
	RegisterResourceInternal(&outId, inRes, RtId(), BaseResource::RRT_Ungrouped);
}

bool ResourceManager::ReplaceResource(ResourceInfoClass* theType, const std::string& theId, BaseResource* theRes)
{
	ResourceInfo* aResInfo = GetResInfoForStringId(theType, theId);
	if (aResInfo == NULL)
		return false;

	RtId anId = aResInfo->mInstanceRtId;
	aResInfo->DeleteResource();
	if (theRes != NULL)
	{
		aResInfo->mInstanceRtId = anId;
		RtDb::GetDb()->ReplaceObjectForId(anId, theRes);
		RtDb::GetDb()->SetObjectDeletionMode(anId, RtDbTable::ODM_Auto);
	}
	return true;
}

bool ResourceManager::LoadAllRsb()
{
	while (mPreLoadList.size() != 0)
	{
		PreLoadTask* aTask = *mPreLoadList.begin();
		mApp->mResStreamsManager->CreateRSBinLocalPath(mPhonePath, mSDCardPath, aTask->RSBFileName, aTask->RSBBuffer, i_phoneBlockFree, i_phoneBlockSize, i_sdcardBlockFree, i_sdcardBlockSize);
		mPreLoadList.pop_front();
	}
	return true;
}

bool ResourceManager::AddDLCRsb(const std::string& basePath, const std::string& inRSBFileName, const std::string& inManifestFileName)
{
	if (inManifestFileName.empty())
		return false;

	if (!inRSBFileName.empty())
	{
		ResStreamsManager* aStreamsManager = mApp->mResStreamsManager;
		if (aStreamsManager == NULL)
			return false;
		if (!aStreamsManager->AddDLCRSB(basePath, inRSBFileName, mPhonePath, mSDCardPath, false))
			return false;
	}
	return ParseResourcesFile(inManifestFileName);
}

void ResourceManager::OnInstanceTableObjectFault(const RtId& inId)
{
	ResourceInfo* aResInfo = RtWeakPtr<ResourceInfo>(RtId(RtDb::SYSTEMTABLE_ResourceInfo, inId.GetSlotIndex(), inId.GetRevision()));
	if (aResInfo != NULL && aResInfo->mResGroup != NULL && !aResInfo->mResGroup->mIsLoaded)
	{
		ResourceGroup* aGroup = aResInfo->mResGroup;
		std::string aResId = aResInfo->GetCoreIdString();
		aGroup->GetLoadableGroup()->Load();
	}
}

void ResourceManager::SetSoundBankInvaild()
{
	ResourceInfoClass::ResMap aResMap = RTC(ResourceInfoTypes::SoundBankRes)->mResMap;
	for (ResourceInfoClass::ResMap::iterator anItr = aResMap.begin(); anItr != aResMap.end(); ++anItr)
	{
		if (anItr->second == NULL)
			continue;

		ResourceInfoTypes::SoundBankRes* aSoundBankRes = anItr->second->Cast<ResourceInfoTypes::SoundBankRes>();
		if (aSoundBankRes == NULL)
			continue;

		if (aSoundBankRes->IsResourceValid())
			aSoundBankRes->GetSoundBank()->SetBankError();
	}
}

void ResourceManager::RemoveUngroupedSharedImage(Image* inImage)
{
	AutoCrit anAutoCrit(gSexyAppBase->mCritSect);
	std::string aUpperPath = StringToUpper(inImage->mFilePath);
	std::pair<std::string, std::string> aKey(aUpperPath, "");
	SharedImageMap::iterator anItr = mUngroupedSharedImageMap.find(aKey);
	if (anItr != mUngroupedSharedImageMap.end())
		mUngroupedSharedImageMap.erase(anItr);
	else
		OutputDebugStrF("ResourceManager::RemoveUngroupedSharedImage: Image not found in ungrouped image map: %s\n", aUpperPath.c_str());
}

void ResourceManager::PrepareLoadResourcesList(const char** theGroups)
{
	if (mApp->mResStreamsManager == NULL || !mApp->mResStreamsManager->IsInitialized("dynamic.rsb"))
		return;

	for (int i = 0; theGroups[i] != NULL; i++)
	{
		uint32 aGroupIndex = mApp->mResStreamsManager->LookupGroup(theGroups[i]);
		if (aGroupIndex != 0xFFFFFFFF)
			mApp->mResStreamsManager->LoadGroup(aGroupIndex);
	}
}

RtWeakPtr<BaseResource> ResourceManager::LoadResourceForStringId(ResourceInfoClass* theType, const std::string& theId)
{
	AutoCrit anAutoCrit(mLoadCrit);
	ResourceInfo* aResInfo = GetResInfoForStringId(theType, theId);
	if (aResInfo == NULL || aResInfo->mFromProgram)
		return RtWeakPtr<BaseResource>(RtId());

	if (aResInfo->IsResourceValid())
		return RtWeakPtr<BaseResource>(aResInfo->GetInstanceRtId());

	ResourceGroup* aGroup = aResInfo->mResGroup;
	if (aGroup != NULL && !aGroup->mIsLoaded)
	{
		std::string aCoreId = aResInfo->GetCoreIdString();
		aGroup->GetLoadableGroup()->Load();
	}

	return RtWeakPtr<BaseResource>(aResInfo->IsResourceValid() ? aResInfo->GetInstanceRtId() : RtId());
}

ResourceInfo* ResourceManager::GetResInfoForStringId(ResourceInfoClass* theType, const std::string& theId)
{
	if (mCurArtResKey.empty() || mCurArtRes != mCurArtResCached)
	{
		mCurArtResCached = mCurArtRes;
		mCurArtResKey = StrFormat("|%d", mCurArtRes);
		mCurLocSetKey = StrFormat("||%8x", mCurLocSet);
		mCurArtResAndLocSetKey = StrFormat("|%d||%8x", mCurArtRes, mCurLocSet);
	}

	std::string aDlcId = "CFDLC_" + theId;
	ResourceInfo* aResInfo = NULL;

	if (theType == NULL)
	{
		for (int i = 0; i < (int)mResInfoClasses.size(); i++)
		{
			ResourceInfoClass::ResMap& aMap = mResInfoClasses[i]->mResMap;

			RES_HASH_TYPE aHash = RES_HASH_FUNC((aDlcId + mCurArtResAndLocSetKey).c_str());
			ResourceInfoClass::ResMap::iterator anItr = aMap.find(aHash);
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC((aDlcId + mCurArtResKey).c_str());
				anItr = aMap.find(aHash);
			}
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC((aDlcId + mCurLocSetKey).c_str());
				anItr = aMap.find(aHash);
			}
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC(aDlcId.c_str());
				anItr = aMap.find(aHash);
			}
			if (anItr != aMap.end())
			{
				aResInfo = anItr->second;
				break;
			}
		}
	}
	else
	{
		ResourceInfoClass::ResMap& aMap = theType->mResMap;

		RES_HASH_TYPE aHash = RES_HASH_FUNC((aDlcId + mCurArtResAndLocSetKey).c_str());
		ResourceInfoClass::ResMap::iterator anItr = aMap.find(aHash);
		if (anItr == aMap.end())
		{
			aHash = RES_HASH_FUNC((aDlcId + mCurArtResKey).c_str());
			anItr = aMap.find(aHash);
		}
		if (anItr == aMap.end())
		{
			aHash = RES_HASH_FUNC((aDlcId + mCurLocSetKey).c_str());
			anItr = aMap.find(aHash);
		}
		if (anItr == aMap.end())
		{
			aHash = RES_HASH_FUNC(aDlcId.c_str());
			anItr = aMap.find(aHash);
		}
		aResInfo = anItr == aMap.end() ? NULL : anItr->second;
	}
	if (aResInfo == NULL)
	{
		if (theType == NULL)
		{
			for (int i = 0; i < (int)mResInfoClasses.size(); i++)
			{
				ResourceInfoClass::ResMap& aMap = mResInfoClasses[i]->mResMap;

				RES_HASH_TYPE aHash = RES_HASH_FUNC((theId + mCurArtResAndLocSetKey).c_str());
				ResourceInfoClass::ResMap::iterator anItr = aMap.find(aHash);
				if (anItr == aMap.end())
				{
					aHash = RES_HASH_FUNC((theId + mCurArtResKey).c_str());
					anItr = aMap.find(aHash);
				}
				if (anItr == aMap.end())
				{
					aHash = RES_HASH_FUNC((theId + mCurLocSetKey).c_str());
					anItr = aMap.find(aHash);
				}
				if (anItr == aMap.end())
				{
					aHash = RES_HASH_FUNC(theId.c_str());
					anItr = aMap.find(aHash);
				}
				if (anItr != aMap.end())
				{
					aResInfo = anItr->second;
					break;
				}
			}
		}
		else
		{
			ResourceInfoClass::ResMap& aMap = theType->mResMap;
			RES_HASH_TYPE aHash = RES_HASH_FUNC((theId + mCurArtResAndLocSetKey).c_str());
			ResourceInfoClass::ResMap::iterator anItr = aMap.find(aHash);
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC((theId + mCurArtResKey).c_str());
				anItr = aMap.find(aHash);
			}
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC((theId + mCurLocSetKey).c_str());
				anItr = aMap.find(aHash);
			}
			if (anItr == aMap.end())
			{
				aHash = RES_HASH_FUNC(theId.c_str());
				anItr = aMap.find(aHash);
			}
			aResInfo = anItr == aMap.end() ? NULL : anItr->second;
		}
	}
	return aResInfo;
}

ResourceInfo* ResourceManager::GetResInfoForPath(ResourceInfoClass* theType, const std::string& thePath)
{
	std::string aPath = Upper(thePath);
	int aLen = (int)aPath.length();
	for (int i = 0; i < aLen; i++)
	{
		if (aPath[i] == '/')
			aPath[i] = '\\';
	}

	uint64 aHash = RES_HASH_FUNC(aPath.c_str());
	ResourceInfoClass::ResMap::iterator anItr = mResFromPathMap.find(aHash);
	ResourceInfoClass::ResMap::iterator anEnd = mResFromPathMap.end();
	if (anItr != anEnd)
	{
		ResourceInfo* aResInfo = anItr->second;
		if (theType == NULL || aResInfo->IsA(theType))
			return aResInfo;
	}

	return NULL;
}

float ResourceManager::GetLoadResourcesListProgress(const std::vector<std::string>& theGroups)
{
	ResStreamsManager* aStreamsManager = mApp->mResStreamsManager;
	if (aStreamsManager != NULL && aStreamsManager->IsInitialized("dynamic.rsb"))
	{
		uint32 aTotalBytes = 0;
		uint32 aBytesLoaded = 0;
		for (size_t i = 0; i < theGroups.size(); i++)
		{
			uint32 aGroupIndex = mApp->mResStreamsManager->LookupGroup(theGroups[i]);
			if (aGroupIndex != 0xFFFFFFFF)
			{
				aBytesLoaded += mApp->mResStreamsManager->GetBytesLoadedForGroup(aGroupIndex);
				aTotalBytes += mApp->mResStreamsManager->GetTotalBytesForGroup(aGroupIndex);
			}
		}
		return (float)((double)aBytesLoaded / (double)aTotalBytes);
	}
	return 0.0f;
}

uint32 ResourceManager::GetLocaleSetForLocaleName(const std::string& theLocaleName)
{
	std::string aLanguage = theLocaleName.substr(0, 2);
	if (aLanguage == "en")
		return 'ENUS';
	if (aLanguage == "fr")
		return 'FRFR';
	if (aLanguage == "es")
		return 'ESES';
	if (aLanguage == "it")
		return 'ITIT';
	if (aLanguage == "de")
		return 'DEDE';
	if (aLanguage == "pt")
		return 'PTBR';
	if (aLanguage == "zh")
		return 'ZHCN';
	return 'ENUS';
}

bool ResourceManager::InitForDecompressRsbFile(int inBaseArtRes, int inCurArtRes, const std::string& inRSBFileName, const std::string& inManifestFileName, bool canIgnore)
{
	if (inManifestFileName.empty())
		return false;

	mBaseArtRes = inBaseArtRes;
	mCurArtRes = inCurArtRes;

	if (!inRSBFileName.empty())
	{
		if (mApp->mResStreamsManager == NULL)
			return false;

		std::string aBasePath = mApp->mFileDriver->GetLoadDataPath();
		std::string aTarRsbPath = "";
		if (!mApp->mResStreamsManager->DecompressRsbFile(aBasePath, inRSBFileName, mPhonePath, mSDCardPath, canIgnore, aTarRsbPath))
			return false;
	}
	return true;
}

void ResourceManager::PreLoadRsb(const std::string& inRSBFileName)
{
	PreLoadTask* aTask = new PreLoadTask();
	aTask->RSBFileName = inRSBFileName;
	aTask->RSBBuffer = new Buffer();

	std::string aLoadPath = mApp->mFileDriver->GetLoadDataPath();
	std::string aPath = aLoadPath + inRSBFileName;
	gSexyAppBase->ReadBufferFromFile(aPath, aTask->RSBBuffer, false);
	if (aTask->RSBBuffer->GetDataLen() <= 0)
	{
		delete aTask->RSBBuffer;
		aTask->RSBBuffer = NULL;
		delete aTask;
		aTask = NULL;
		return;
	}

	if (aTask->RSBBuffer != NULL)
		mPreLoadList.push_back(aTask);
}

ResourceManager::ResourceManager(SexyAppBase* theApp)
	: mResGroupTable(NULL)
	, mInfoTable(NULL)
	, mHiddenInfoTable(NULL)
	, mInstanceTable(NULL)
	, mHiddenInstanceTable(NULL)
	, mUngroupedInstanceTable(NULL)
	, mbResetTable(false)
	, mDelayLoadedRSBSlotCount(0)
	, mBaseArtRes(0)
	, mCurArtRes(0)
	, mCurLocSet('ENUS')
{
	mApp = theApp;
	mCurArtResCached = -1;
	mReloadIdx = 0;

	unsigned long aClassCount = RtClass::StaticGetClassCount();
	for (unsigned long i = 0; i < aClassCount; i++)
	{
		ResourceInfoClass* aClass = RtClass::StaticGetClassIndexed(i)->Cast<ResourceInfoClass>();
		if (aClass != NULL)
		{
			mResInfoClasses.push_back(aClass);
			RtName aName = aClass->GetManifestTypeName();
			if (aName)
				mManifestTypeNameToInfoClassMap[aName] = aClass;
		}
	}

	RtDbTable::TableOptions anOptions;
	anOptions.mDisplayName = "Ungrouped Resource Table";
	anOptions.mTableName = L"ResourceManager.UngroupedResources";
	mUngroupedInstanceTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceInstancesUngrouped, &anOptions);

	ResetTables(0);

	mPhonePath = Android::Resources::GetUserDataFolder((AndroidAppDriver*)mApp);
	mSDCardPath = Android::Resources::GetExternalFilesDirectory((AndroidAppDriver*)mApp);
	i_phoneBlockFree = Android::Resources::GetFileSystemBlocksFree(mPhonePath);
	i_phoneBlockSize = Android::Resources::GetFileSystemBlockSize(mPhonePath);
	i_sdcardBlockFree = Android::Resources::GetFileSystemBlocksFree(mSDCardPath);
	i_sdcardBlockSize = Android::Resources::GetFileSystemBlockSize(mSDCardPath);
}

ResourceManager::~ResourceManager()
{
	for (RtDbTable::Iterator anItr(mResGroupTable, mResGroupTable->GetSharedIteratorStorage()); anItr; ++anItr)
	{
		ResourceGroup* aGroup = RtWeakPtr<ResourceGroup>(*anItr);
		aGroup->Unload();
	}

	int aCount = (int)mResInfoClasses.size();
	for (int i = 0; i < aCount; i++)
		mResInfoClasses[i]->mResMap.clear();

	mUngroupedSharedImageMap.clear();

	delete mInstanceTable;
	delete mHiddenInstanceTable;
	delete mInfoTable;
	delete mHiddenInfoTable;
	delete mResGroupTable;

	for (RtDbTable::Iterator anItr(mUngroupedInstanceTable, mUngroupedInstanceTable->GetSharedIteratorStorage()); anItr; ++anItr)
	{
		RtWeakPtr<ResourceInfo> aRes(*anItr);
		ResourceInfo* anInfo = aRes;
		std::string anIdStr;
		aRes.GetId().ToString(anIdStr, true);
	}

	delete mUngroupedInstanceTable;
}

void ResourceManager::GetImage(RtMixedPtr<Image>& outImage, const std::string& theFileName, const GetImageOptions* theOpts, bool* isNew)
{
	outImage.SetId(RtId(), false);

	GetImageOptions aDefaultOpts;
	if (theOpts == NULL)
		theOpts = &aDefaultOpts;

	SharedImageMap& aSharedImageMap = theOpts->mResGroup != NULL ? theOpts->mResGroup->mSharedImageMap : mUngroupedSharedImageMap;

	std::string aFileName;
	int aPipePos = (int)theFileName.find('|');
	if (aPipePos == -1)
	{
		aFileName = theFileName;
	}
	else
	{
		ResourceInfo* aResInfo = GetResInfoForStringIdT<Image>(theFileName.substr(aPipePos + 1));
		if (aResInfo != NULL && aResInfo->GetInstancePtr() != NULL)
		{
			outImage.SetId(aResInfo->GetInstanceRtId(), false);
			return;
		}
		aFileName = theFileName.substr(0, aPipePos);
	}

	bool aNoShare = theOpts->mNoShare;
	std::pair<std::string, std::string> anImageKey;
	if (!aNoShare)
	{
		AutoCrit anAutoCrit(gSexyAppBase->mCritSect);
		std::string anUpperName = StringToUpper(aFileName);
		std::string anUpperVariant = StringToUpper(theOpts->mVariant);
		anImageKey = std::pair<std::string, std::string>(anUpperName, anUpperVariant);

		SharedImageMap::iterator anItr = aSharedImageMap.find(anImageKey);
		if (anItr != aSharedImageMap.end())
		{
			if (isNew != NULL)
				*isNew = false;
			outImage.SetId(anItr->second, &aSharedImageMap == &mUngroupedSharedImageMap);
			return;
		}

		if (isNew != NULL)
			*isNew = true;
		if (theOpts->mTestOnly)
			return;
	}
	else
	{
		if (isNew != NULL)
			*isNew = true;
		if (theOpts->mTestOnly)
			return;
	}

	DeviceImage* anImage;
	if (aFileName.size() == 0 || aFileName[0] != '!')
	{
		if (theOpts->mIsInAtlas)
		{
			anImage = new DeviceImage(gSexyAppBase);
			anImage->AddImageFlags(ImageFlag_NoTriRep);
			anImage->mWidth = theOpts->mUseWidth;
			anImage->mHeight = theOpts->mUseHeight;
			anImage->mFilePath = aFileName;
		}
		else
		{
			anImage = BuildImage(aFileName, false, theOpts->mAllowTriReps);
			if (anImage == NULL)
				return;
		}
	}
	else
	{
		anImage = new DeviceImage(gSexyAppBase);
		anImage->AddImageFlags(ImageFlag_NoTriRep);
		if (!aNoShare)
			anImage->mFilePath = aFileName;
	}

	if (theOpts->mInfoId)
	{
		if (theOpts->mInfoId.GetTableIndex() == RtDb::SYSTEMTABLE_ResourceInfo)
			RegisterResourceInternal(&outImage, anImage, theOpts->mInfoId, BaseResource::RRT_Normal);
		else
			RegisterResourceInternal(&outImage, anImage, theOpts->mInfoId, BaseResource::RRT_Hidden);
	}
	else
	{
		RegisterResourceInternal(&outImage, anImage, RtId(), BaseResource::RRT_Ungrouped);
	}

	if (!aNoShare)
	{
		aSharedImageMap[anImageKey] = outImage.GetId();
		if (&aSharedImageMap == &mUngroupedSharedImageMap)
			anImage->AddImageFlags(ImageFlag_UngroupedSharedImage);
	}
}

void ResourceManager::ResetTables(uint32 inSlotCount)
{
	delete mInstanceTable;
	delete mHiddenInstanceTable;
	delete mInfoTable;
	delete mHiddenInfoTable;
	delete mResGroupTable;

	RtDbTable::TableOptions anOptions;
	anOptions.mDisplayName = "Resource Groups";
	anOptions.mTableName = L"ResourceManager.ResourceGroups";
	mResGroupTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceGroups, &anOptions);

	anOptions = RtDbTable::TableOptions();
	anOptions.mDisplayName = "Resource Info";
	anOptions.mTableName = L"ResourceManager.ResourceInfo";
	anOptions.mInitialSlotCount = inSlotCount;
	mInfoTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceInfo, &anOptions);

	anOptions = RtDbTable::TableOptions();
	anOptions.mDisplayName = "Resource Info (Hidden)";
	anOptions.mTableName = L"ResourceManager.ResourceInfoHidden";
	anOptions.mInitialSlotCount = inSlotCount;
	mHiddenInfoTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceInfoHidden, &anOptions);

	anOptions = RtDbTable::TableOptions();
	anOptions.mDisplayName = "Resource Instances";
	anOptions.mTableName = L"ResourceManager.ResourceInstances";
	anOptions.mInitialSlotCount = inSlotCount;
	mInstanceTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceInstances, &anOptions);
	mInstanceTable->OnWatchedIdObjectAccessFault.Connect(*this, &ResourceManager::OnInstanceTableObjectFault);

	anOptions = RtDbTable::TableOptions();
	anOptions.mDisplayName = "Resource Instances (Hidden)";
	anOptions.mTableName = L"ResourceManager.ResourceInstancesHidden";
	mHiddenInstanceTable = RtDb::GetDb()->CreateTable(RtDb::SYSTEMTABLE_ResourceInstancesHidden, &anOptions);

	for (uint32 i = 0; i < inSlotCount; i++)
	{
		RtId anInfoId = mInfoTable->AllocId(NULL, RtDbTable::ODM_Auto, true, NULL);
		anInfoId = mInstanceTable->AllocId(NULL, RtDbTable::ODM_Auto, true, NULL);
		mInstanceTable->SetObjectIsWatched(anInfoId, true);
	}
}

bool ResourceManager::ResizeTables(uint32 iAdvancedSlotCount, const std::string& theFilename)
{
	if (GetDelayLoadedRSBSlotCount() != 0)
	{
		if (IsDelayLoadRSB(theFilename))
			return true;
	}

	int aSlotIndex = mInfoTable->GetTableOptions()->mInitialSlotCount;
	mInfoTable->ResizeTable(iAdvancedSlotCount, theFilename);
	mHiddenInfoTable->ResizeTable(iAdvancedSlotCount, theFilename);
	mInstanceTable->ResizeTable(iAdvancedSlotCount, theFilename);

	if (GetDelayLoadedRSBSlotCount() != 0 && theFilename == GetLastNonDelayLoadRSBManifestName())
		iAdvancedSlotCount += mDelayLoadedRSBSlotCount;

	for (uint32 i = aSlotIndex; i < aSlotIndex + iAdvancedSlotCount; i++)
	{
		RtId anInfoId = mInfoTable->AllocId(NULL, RtDbTable::ODM_Auto, true, NULL);
		anInfoId = mInstanceTable->AllocId(NULL, RtDbTable::ODM_Auto, true, NULL);
		mInstanceTable->SetObjectIsWatched(anInfoId, true);
	}
	return true;
}

void ResourceManager::Clear()
{
	for (RtDbTable::Iterator anItr(mResGroupTable); anItr; ++anItr)
	{
		ResourceGroup* aGroup = RtWeakPtr<ResourceGroup>(*anItr);
		if (aGroup != NULL && aGroup->IsLoadableGroup())
		{
			if (aGroup->IsFileIndexLoaded())
				aGroup->UnloadFileIndex();

			if (aGroup->IsLoaded())
				aGroup->Unload();
		}
	}

	int aCount = (int)mResInfoClasses.size();
	for (int i = 0; i < aCount; i++)
		mResInfoClasses[i]->mResMap.clear();

	if (mApp->mResStreamsManager != NULL)
		mApp->mResStreamsManager->Clear();

	mResFromPathMap.clear();
	mUngroupedSharedImageMap.clear();
}

bool ResourceManager::Init(int inBaseArtRes, int inCurArtRes, const std::string& inRSBFileName, const std::string& inManifestFileName, bool canIgnore)
{
	if (inManifestFileName.empty())
	{
		Fail("ResourceManager::Init: Manifest file name is empty; please supply relative path to resources RTON file.");
		ShowResourceError(true);
		return false;
	}

	mBaseArtRes = inBaseArtRes;
	mCurArtRes = inCurArtRes;

	if (!inRSBFileName.empty())
	{
		if (mApp->mResStreamsManager == NULL)
		{
			Fail("ResourceManager::Init: RSB path provided but ResStreamsManager does not exist");
			ShowResourceError(true);
			return false;
		}

		if (!mApp->mResStreamsManager->InitializeWithRSB(inRSBFileName, mPhonePath, mSDCardPath, canIgnore))
		{
			Fail("ResourceManager::Init: RSB Initialization failed");
			if (canIgnore)
				return false;

			ShowResourceError(true);
			return false;
		}
	}

	SexyTime();
	if (!ParseResourcesFile(inManifestFileName))
	{
		ShowResourceError(true);
		return false;
	}
	return true;
}

bool ResourceManager::AddRsb(const std::string& basePath, const std::string& inRSBFileName, const std::string& inManifestFileName)
{
	if (inManifestFileName.empty())
	{
		Fail("ResourceManager::Init: Manifest file name is empty; please supply relative path to resources RTON file.");
		ShowResourceError(true);
		return false;
	}

	if (!inRSBFileName.empty())
	{
		if (mApp->mResStreamsManager == NULL)
		{
			Fail("ResourceManager::Init: RSB path provided but ResStreamsManager does not exist");
			ShowResourceError(true);
			return false;
		}
		if (!mApp->mResStreamsManager->AddRSB(basePath, inRSBFileName, mPhonePath, mSDCardPath, false))
		{
			Fail("ResourceManager::Init: RSB Initialization failed");
			ShowResourceError(true);
			return false;
		}
	}

	SexyTime();
	if (!ParseResourcesFile(inManifestFileName))
	{
		ShowResourceError(true);
		return false;
	}
	return true;
}

uint32 ResourceManager::ReadResourceFileSlotCount(const std::string& theFilename)
{
	RtSerialBuffer* aBuffer = gSexyAppBase->CreateReadBufferFromFile(theFilename, true);
	if (aBuffer == NULL)
	{
		OutputDebugStrF("ResourceManager::ParseResourcesFile: Failed ReadBuffer from [%s]", theFilename.c_str());
		Fail("Unable to read resource file: " + theFilename);
		return 0;
	}

	mRtonReader = new RtSerialRtonReader(aBuffer->GetDataPtr(), aBuffer->GetDataSize());
	if (!mRtonReader->BeginDocumentObject())
	{
		Fail("Invalid document object in resource file: " + theFilename);
		delete mRtonReader;
		mRtonReader = NULL;
		delete aBuffer;
		return 0;
	}

	uint32 aSlotCount = mRtonReader->ReadInt32("slot_count", 0);
	delete aBuffer;
	mRtonReader->EndDocumentObject();
	delete mRtonReader;
	mRtonReader = NULL;
	return aSlotCount;
}

RtWeakPtr<BaseResource> ResourceManager::GetResourceForStringId(ResourceInfoClass* theType, const std::string& theId, bool optional)
{
	if (gSexyAppBase->mShutdown)
		return RtId();

	if (theId.empty())
		return RtId();

	ResourceInfo* aResInfo = NULL;
	if (theType == NULL)
	{
		for (int i = 0; i < (int)mResInfoClasses.size(); i++)
		{
			aResInfo = GetResInfoForStringId(mResInfoClasses[i], theId);
			if (aResInfo != NULL)
				break;
		}
	}
	else
	{
		aResInfo = GetResInfoForStringId(theType, theId);
	}

	if (optional)
		return aResInfo != NULL ? aResInfo->GetInstanceRtId() : RtId();

	if (aResInfo != NULL)
	{
		RtWeakPtr<BaseResource> aResource = aResInfo->GetInstanceRtId();
		if (aResource)
			return aResource.GetId();
	}

	Fail(StrFormat("%s resource not found: %s", theType != NULL ? theType->GetName() : "Unknown-type", theId.c_str()));
	return RtId();
}

RtWeakPtr<BaseResource> ResourceManager::GetResourceForPath(ResourceInfoClass* theType, const std::string& thePath, bool optional)
{
	if (gSexyAppBase->mShutdown)
		return RtId();

	ResourceInfo* aResInfo = NULL;
	if (theType == NULL)
	{
		for (int i = 0; i < (int)mResInfoClasses.size(); i++)
		{
			aResInfo = GetResInfoForPath(mResInfoClasses[i], thePath);
			if (aResInfo != NULL)
				break;
		}
	}
	else
	{
		aResInfo = GetResInfoForPath(theType, thePath);
	}

	if (optional)
		return aResInfo != NULL ? aResInfo->GetInstanceRtId() : RtId();

	if (aResInfo != NULL)
	{
		RtWeakPtr<BaseResource> aResource = aResInfo->GetInstanceRtId();
		if (aResource)
			return aResource.GetId();
	}

	Fail(StrFormat("%s resource not found for path: %s", theType != NULL ? theType->GetName() : "Unknown-type", thePath.c_str()));
	return RtId();
}

DeviceImage* ResourceManager::BuildImage(const std::string& theFileName, bool commitBits, bool allowTriReps)
{
	ResStreamsManager* aResStreamsManager = gSexyAppBase->mResStreamsManager;
	if (aResStreamsManager != NULL && aResStreamsManager->IsInitialized("dynamic.rsb"))
	{
		std::string aFileName = theFileName + ".ptx";
		uint32 aGroupIndex = aResStreamsManager->GetGroupForFile(aFileName, false);
		if (aGroupIndex != 0xFFFFFFFF)
		{
			Image* anImage = NULL;
			if (aResStreamsManager->GetImage(aGroupIndex, aFileName, &anImage))
				return (DeviceImage*)anImage;
		}
	}

	DeviceImage* anOptimizedImage = gSexyAppBase->mAppDriver->GetOptimizedImage(theFileName, commitBits, allowTriReps);
	if (anOptimizedImage != NULL)
		return anOptimizedImage;

	anOptimizedImage = gSexyAppBase->mAppDriver->GetOptimizedImage(theFileName, commitBits, allowTriReps);
	if (anOptimizedImage != NULL)
		return anOptimizedImage;

	AutoCrit anAutoCrit(gSexyAppBase->mGetImageCritSect);
	ImageLib::Image* aLoadedImage = ImageLib::GetImage(theFileName);
	if (aLoadedImage == NULL)
		return NULL;

	DeviceImage* aNewImage = new DeviceImage(gSexyAppBase);
	if (!allowTriReps)
		aNewImage->AddImageFlags(ImageFlag_NoTriRep);
	aNewImage->SetBits(aLoadedImage->GetBits(), aLoadedImage->GetWidth(), aLoadedImage->GetHeight(), commitBits);
	aNewImage->mFilePath = theFileName;
	delete aLoadedImage;
	return aNewImage;
}

uint32 ResourceManager::GetLocSetForLocaleName(const std::string& theLocaleName)
{
	if (ResourceManagerInfo::sInstance != NULL)
	{
		ResGenInfo* aInfo = NULL;
		{
			ResGenInfoMap::iterator anItr = ResourceManagerInfo::sInstance->mResGenInfoMap.find("properties/resources.rton");
			if (anItr != ResourceManagerInfo::sInstance->mResGenInfoMap.end())
			{
				aInfo = &anItr->second;
			}
			else
			{
				for (anItr = ResourceManagerInfo::sInstance->mResGenInfoMap.begin(); anItr != ResourceManagerInfo::sInstance->mResGenInfoMap.end(); ++anItr)
				{
					if (!anItr->second.mRgLocales.empty())
					{
						aInfo = &anItr->second;
						break;
					}
				}
			}
		}

		if (aInfo == NULL || aInfo->mRgLocales.empty())
			return 'ENUS';

		std::string aLocaleName = Upper(theLocaleName);
		{
			std::string aStripped;
			for (const char* aChar = aLocaleName.c_str(); *aChar; aChar++)
			{
				if (*aChar != '-')
					aStripped += *aChar;
			}
			aLocaleName = aStripped;
		}

		size_t aLength = aLocaleName.length();
		if (aLength <= 1)
			return 'ENUS';

		for (int aMatchLen = std::min((int)aLength, 4); aMatchLen > 1; aMatchLen--)
		{
			for (int i = 0; i < (int)aInfo->mRgLocales.size(); i++)
			{
				uint32 aLocSet = aInfo->mRgLocales[i];
				char aCode[4];
				aCode[0] = aLocSet >> 24;
				aCode[1] = aLocSet >> 16;
				aCode[2] = aLocSet >> 8;
				aCode[3] = aLocSet;
				int j;
				for (j = 0; j < aMatchLen; j++)
				{
					if (aLocaleName[j] != aCode[j])
						break;
				}
				if (j == aMatchLen)
					return aLocSet;
			}
		}

		return 'ENUS';
	}

	return 'ENUS';
}

bool ResourceManager::ParseGroupResources(ResourceGroup* theGroup, uint32 uBaseIndex)
{
	uint32 aCount = 0;
	if (!mRtonReader->BeginArray("resources", aCount))
	{
		Fail("Missing resources array");
		return false;
	}

	for (uint32 i = 0; i < aCount; i++)
	{
		mRtonReader->BeginObject(NULL);

		{
			const char* aTypeName = mRtonReader->ReadStringDirect("type");
			if (aTypeName == NULL)
			{
				Fail("No resource \"type\" found");
				return false;
			}

			RtName aTypeRtName = StringToWString(aTypeName);
			ManifestTypeNameToInfoClassMap::iterator aTypeItr = mManifestTypeNameToInfoClassMap.find(aTypeRtName);
			if (aTypeItr != mManifestTypeNameToInfoClassMap.end())
			{
				ResourceInfoClass::FPreCreateFilter aFilter = aTypeItr->second->GetPreCreateFilterFunc();
				if (aFilter == NULL || aFilter(this))
				{
					ResourceInfo* aResInfo = aTypeItr->second->New()->Cast<ResourceInfo>();

					int aSlot = mRtonReader->ReadInt32("slot", -1);
					if (aSlot >= 0)
					{
						RtId anId(RtDb::SYSTEMTABLE_ResourceInfo, aSlot + uBaseIndex, true);
						mInfoTable->ReplaceObjectForId(anId, aResInfo);
						aResInfo->SetRtId(anId);
					}
					else
					{
						RtId anId = mHiddenInfoTable->AllocId(aResInfo);
						aResInfo->SetRtId(anId);
					}

					if (!ParseCommonResource(aResInfo, aTypeItr->second, theGroup))
						return false;
					if (!aResInfo->ParseRton())
						return false;

					aResInfo->ApplyConfig();
					aResInfo->mReloadIdx = mReloadIdx;
				}
			}
			else
			{
				Fail(StrFormat("Unsupported resource type \"%s\"", aTypeName));
				return false;
			}
		}

		mRtonReader->EndObject();
	}

	mRtonReader->EndArray();
	return true;
}

int ResourceManager::GetResourceCount(ResourceInfoClass* theType, bool curArtResOnly, bool curLocSetOnly)
{
	int aCount = 0;
	if (theType == NULL)
	{
		for (int i = 0; i < (int)mResInfoClasses.size(); i++)
			aCount += GetResourceCount(mResInfoClasses[i], curArtResOnly, curLocSetOnly);
		return aCount;
	}

	ResourceInfoClass::ResMap& aMap = theType->mResMap;
	if (!curArtResOnly && !curLocSetOnly)
		return (int)aMap.size();

	for (ResourceInfoClass::ResMap::iterator anItr = aMap.begin(); anItr != aMap.end(); ++anItr)
	{
		ResourceInfo* aResInfo = anItr->second;
		if (curArtResOnly && aResInfo->mArtRes != 0 && aResInfo->mArtRes != mCurArtRes)
			continue;
		if (curLocSetOnly && aResInfo->mLocSet != 0 && aResInfo->mLocSet != mCurLocSet)
			continue;
		if (!aResInfo->mFromProgram)
			aCount++;
	}
	return aCount;
}

RtId ResourceManager::RegisterResourceInternal(RtMixedPtrBase* outId, BaseResource* inRes, const RtId& inInfoId, BaseResource::EResourceRegistrationType inType)
{
	if (outId != NULL)
		outId->SetId(RtId(), false);

	if (inRes == NULL)
		return RtId();

	if (inRes->GetRtId())
		return RtId();

	if (inType == BaseResource::RRT_Normal)
	{
		RtId anId(RtDb::SYSTEMTABLE_ResourceInstances, inInfoId.GetSlotIndex(), inInfoId.GetRevision());
		RtDb::GetDb()->ReplaceObjectForId(anId, inRes);
		RtDb::GetDb()->SetObjectDeletionMode(anId, RtDbTable::ODM_Auto);
		inRes->mResourceRtId = anId;
		inRes->mInfoRtId = inInfoId;
		if (outId != NULL)
			outId->SetId(anId, false);
		return anId;
	}
	else if (inType == BaseResource::RRT_Hidden)
	{
		RtId anId = RtDb::GetDb()->AllocId(RtDb::SYSTEMTABLE_ResourceInstancesHidden, inRes, RtDbTable::ODM_Auto, true, NULL);
		inRes->mResourceRtId = anId;
		inRes->mInfoRtId = inInfoId;
		if (outId != NULL)
			outId->SetId(anId, false);
		return anId;
	}
	else if (inType == BaseResource::RRT_Ungrouped)
	{
		RtId anId = RtDb::GetDb()->AllocId(RtDb::SYSTEMTABLE_ResourceInstancesUngrouped, inRes, RtDbTable::ODM_Auto, true, NULL);
		inRes->mResourceRtId = anId;
		inRes->mInfoRtId = RtId();
		if (outId != NULL)
		{
			outId->SetId(anId, true);
			outId->Possess();
		}
		return anId;
	}

	return RtId();
}
