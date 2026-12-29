//
//  ResStreamsManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/ResStreamsManager.h"
#include "SexyAppFramework/drivers/app/android/JavaInterface.h"
#include "SexyAppFramework/SexyTime.h"
#include "SexyAppFramework/DeviceImage.h"
#include "SexyAppFramework/Crypt/SexyZlib.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"

using namespace Sexy;

bool CheckFileTag(std::string, std::string);

static PrimeTypeface* sDebugTypeface;

static void Align(uint32& theSize, int theBytes)
{
	int mod = theSize % theBytes;
	theSize += mod ? theBytes - mod : 0;
}

/////////////// Groups ///////////////

bool ResStreamsManager::IsGroupLoaded(const std::string& theGroupName)
{
	return IsGroupLoaded(LookupGroup(theGroupName));
}

bool ResStreamsManager::LoadGroup(const std::string& theGroupName)
{
	return LoadGroup(LookupGroup(theGroupName));
}

bool ResStreamsManager::ForceLoadGroup(const std::string& theGroupName, const std::string& theDbgReason)
{
	return ForceLoadGroup(LookupGroup(theGroupName), theDbgReason);
}

bool ResStreamsManager::ForceLoadGroup(uint32 theGroupId, const std::string& theDbgReason)
{
	if (theGroupId == UNKNOWN_GROUP)
		return false;

	GroupStatus aStatus = GetGroupStatus(theGroupId);
	if (aStatus == RESIDENT)
		return true;

	std::string aGroupName;
	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		aGroupName = (const char*)GetComposite(GET_COMPOSITE_GROUP(theGroupId));
	}
	else
	{
		RSBDesc* aRsbDesc = NULL;
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		aGroupName = aRsbDesc->mGroups[theGroupId - aRsbDesc->mBaseIndex].mName;
	}

	if (aStatus == NOT_RESIDENT)
	{
		if (!LoadGroup(theGroupId))
			return false;
	}

	while (!IsGroupLoaded(theGroupId) && !gSexyAppBase->mShutdown)
	{
		if (HasError())
		{
			OutputDebugStrF("RSB Error: Could not load group '%s'.\n", aGroupName.c_str());
			return false;
		}

		Update();
	}

	return IsGroupLoaded(theGroupId);
}

bool ResStreamsManager::DeleteGroup(const std::string& theGroupName)
{
	return DeleteGroup(LookupGroup(theGroupName));
}

bool ResStreamsManager::IsGroupLoaded(uint32 theGroupId)
{
	return theGroupId != UNKNOWN_GROUP && GetGroupStatus(theGroupId) == RESIDENT;
}

/////////////// Loading ///////////////

void ResStreamsManager::OnGPUDataFinished(ResStreamsLoadDesc* theDesc)
{
	theDesc->gpu_data_loaded = true;
}

/////////////// Stats ///////////////

uint32 ResStreamsManager::GetTotalBytesForGroup(RSBDesc* pRsbDesc, uint32 theGroupId)
{
	if (!pRsbDesc)
		return -1;

	ResStreamGroupDescriptor* aDesc = pRsbDesc->mGroups[theGroupId].mDesc;
	return aDesc->data_resident_total_size + aDesc->data_gpu_total_size + aDesc->data_transient_total_size;
}

void ResStreamsManager::ExecuteTasks()
{
}

void ResStreamsManager::LostFocus()
{
}

void ResStreamsManager::ForceLoadGPUData(int theGroupId)
{
	RSBDesc* aRsbDesc = NULL;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && aDesc->mBaseIndex + aDesc->mNumGroups > theGroupId)
		{
			aRsbDesc = aDesc;
			break;
		}
	}

	aRsbDesc->mGroups[theGroupId - aRsbDesc->mBaseIndex].mStatus = PREPARING;
	ResStreamsLoadDesc* aLoadDesc = new ResStreamsLoadDesc();
	aLoadDesc->file = aRsbDesc->mFile;
	aLoadDesc->group = &aRsbDesc->mGroups[theGroupId];
	aLoadDesc->instance = aLoadDesc->group->mLoadedAtInstance;
	aLoadDesc->pool = &aRsbDesc->mPools[aLoadDesc->group->mPoolIndex];
	aLoadDesc->want_resident_data = false;
	aLoadDesc->report_load_stats = false;
	mLoadingQueue.push_back(aLoadDesc);
	mIsIdle = false;
}

void ResStreamsManager::GotFocus()
{
	if (mbShouldForceReloadOnFocus)
	{
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			for (uint32 i = 0; i < aDesc->mNumGroups; i++)
			{
				if (GetGroupStatus(aDesc->mBaseIndex + i) == PREPARING)
				{
					DeleteGroup(aDesc->mBaseIndex + i);
					ForceLoadGroup(aDesc->mBaseIndex + i, "Preparing group");
				}
			}

			std::vector<bool> aValidGroups;
			aValidGroups.resize(aDesc->mNumGroups);
			for (uint32 i = 0; i < aDesc->mNumGroups; i++)
			{
				if (IsGroupLoaded(aDesc->mBaseIndex + i) && ValidateGroupResources(aDesc->mBaseIndex + i))
					aValidGroups[i] = true;
			}
			for (uint32 i = 0; i < aDesc->mNumGroups; i++)
			{
				if (aValidGroups[i])
					ForceLoadGPUData(aDesc->mBaseIndex + i);
			}
		}
		while (true)
		{
			if (mIsIdle)
				break;
			Update();
		}
	}
}

bool ResStreamsManager::IsCompositeChildActive(ResStreamCompositeDescriptor::Child& theChildGroup)
{
	if (theChildGroup.resolution != 0 && theChildGroup.resolution != mApp->mResourceManager->mCurArtRes)
		return false;

	if (theChildGroup.locale != 0)
		return theChildGroup.locale == mApp->mResourceManager->mCurLocSet;

	return true;
}

bool ResStreamsManager::LoadGroup(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return false;
	if (!CanLoadGroup(theGroupId))
		return false;
	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
		for (; anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}
		if (!aRsbDesc)
			return false;
		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
			{
				if (!LoadGroup(aRsbDesc, aComposite->children[i].group_id))
					return false;
			}
		}
		return true;
	}
	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = -1;
	std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}
	return LoadGroup(aRsbDesc, aLocalId);
}

bool ResStreamsManager::LoadGroup(RSBDesc* pRsbDesc, uint32 theGroupId)
{
	if (!pRsbDesc || theGroupId == UNKNOWN_GROUP)
		return false;

	AutoCrit aCrit(mLoadingQueueCritSect);
	if (pRsbDesc->mGroups[theGroupId].mStatus != PREPARING && pRsbDesc->mGroups[theGroupId].mStatus != RESIDENT)
	{
		mIsIdle = false;
		ResStreamsLoadDesc* aLoadDesc = new ResStreamsLoadDesc();
		aLoadDesc->file = pRsbDesc->mFile;
		aLoadDesc->group = &pRsbDesc->mGroups[theGroupId];
		aLoadDesc->pool = &pRsbDesc->mPools[pRsbDesc->mGroups[theGroupId].mPoolIndex];
		aLoadDesc->instance = aLoadDesc->pool->LockInstanceForGroup(&pRsbDesc->mGroups[theGroupId], theGroupId);
		mLoadingQueue.push_back(aLoadDesc);
		pRsbDesc->mGroups[theGroupId].mStatus = PREPARING;
	}

	return true;
}

bool ResStreamsManager::DeleteGroup(RSBDesc* pRsbDesc, uint32 theGroupId)
{
	if (!pRsbDesc || theGroupId == UNKNOWN_GROUP)
		return false;

	ResStreamsGroup* aGroup = &pRsbDesc->mGroups[theGroupId];
	if (aGroup->GetStatus() == RESIDENT)
	{
		aGroup->mPool->UnlockInstanceForGroup(aGroup);
		if (pRsbDesc->mGroups[theGroupId].mPool->GetOccupantCount() == 0 && !(pRsbDesc->mGroups[theGroupId].mPool->mFlags & 2))
			pRsbDesc->mGroups[theGroupId].mPool->Destroy();

		pRsbDesc->mGroups[theGroupId].mStatus = NOT_RESIDENT;
		pRsbDesc->mGroups[theGroupId].Reset();
	}

	return true;
}

bool ResStreamsManager::DeleteGroup(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return false;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
				DeleteGroup(aRsbDesc, aComposite->children[i].group_id);
		}

		return true;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = -1;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	return DeleteGroup(aRsbDesc, aLocalId);
}

bool ResStreamsManager::LoadGroupFileIndex(uint32 theGroupId)
{
	if (IS_COMPOSITE_GROUP(theGroupId))
		return false;

	RSBDesc* aRsbDesc = NULL;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			break;
		}
	}

	return aRsbDesc->mGroups[theGroupId - aRsbDesc->mBaseIndex].LoadGroupFileIndex(aRsbDesc->mFile);
}

bool ResStreamsManager::UnloadGroupFileIndex(uint32 theGroupId)
{
	if (IS_COMPOSITE_GROUP(theGroupId))
		return false;

	RSBDesc* aRsbDesc = NULL;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			break;
		}
	}

	aRsbDesc->mGroups[theGroupId - aRsbDesc->mBaseIndex].Reset();
	return true;
}

bool ResStreamsManager::LoadGroupFileIndex(const std::string& theGroupName)
{
	return LoadGroupFileIndex(LookupGroup(theGroupName));
}

bool ResStreamsManager::UnloadGroupFileIndex(const std::string& theGroupName)
{
	return UnloadGroupFileIndex(LookupGroup(theGroupName));
}

ResStreamsManager::GroupStatus ResStreamsManager::GetGroupStatus(const std::string& theGroupName)
{
	return GetGroupStatus(LookupGroup(theGroupName));
}

ResStreamsManager::GroupStatus ResStreamsManager::GetGroupStatus(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return NOT_RESIDENT;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
		for (; anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		if (!aRsbDesc)
			return NOT_RESIDENT;

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		GroupStatus aStatus = RESIDENT;
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
			{
				GroupStatus aChildStatus = aRsbDesc->mGroups[aComposite->children[i].group_id].GetStatus();
				if (aChildStatus < aStatus)
					aStatus = aChildStatus;
			}
		}

		return aStatus;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = -1;
	std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	if (!aRsbDesc)
		return NOT_RESIDENT;

	return aRsbDesc->mGroups[aLocalId].GetStatus();
}

bool ResStreamsManager::CanLoadGroup(const std::string theGroupName)
{
	return CanLoadGroup(LookupGroup(theGroupName));
}

bool ResStreamsManager::GetFileLocation(uint32 theGroupId, const std::string& theFileName, uint32* theIndex, uint32* theSize) const
{
	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	std::list<RSBDesc*>::const_iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	if (!aRsbDesc)
		return false;

	ResStreamFileLocationInfo* aLocation = (ResStreamFileLocationInfo*)aRsbDesc->mGroups[aLocalId].GetFileIndexData(theFileName);
	if (!aLocation)
		return false;

	*theIndex = aRsbDesc->mGroups[aLocalId].mFileLocation + aLocation->location + aRsbDesc->mGroups[aLocalId].mDesc->data_resident_location;
	*theSize = aLocation->size;
	return true;
}

bool ResStreamsManager::CanLoadGroup(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return false;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
		for (; anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
			{
				if (!aRsbDesc->mGroups[aComposite->children[i].group_id].CanLoad())
					return false;
			}
		}

		return true;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	return aRsbDesc->mGroups[aLocalId].CanLoad();
}

void ResStreamsManager::PurgeResidentData(uint32 i_groupId)
{
	if (IS_COMPOSITE_GROUP(i_groupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(i_groupId);
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aRsbDesc = *anItr;
			if (aRsbDesc && aCompositeId < aRsbDesc->mBaseIndex + aRsbDesc->mNumGroups)
			{
				ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
				for (uint32 i = 0; i < aComposite->children_count; i++)
				{
					ResStreamsPool* aPool = aRsbDesc->mGroups[aComposite->children[i].group_id].mPool;
					if (aPool->mResidentBuffer)
					{
						free(aPool->mResidentBuffer);
						aPool->mResidentBuffer = NULL;
						for (uint32 j = 0; j < aPool->mNumInstances; j++)
							aPool->mInstances[j].mResidentData = NULL;
					}
				}

				break;
			}
		}
	}
}

void ResStreamsManager::PurgeResidentData(const std::string& i_groupName)
{
	PurgeResidentData(LookupGroup(i_groupName));
}

bool ResStreamsManager::HasError()
{
	return mHasError;
}

void ResStreamsManager::FlagError()
{
	mHasError = true;
}

uint32 ResStreamsManager::GetBytesLoadedForGroup(RSBDesc* pRsbDesc, uint32 theGroupId)
{
	if (!pRsbDesc)
		return 0;

	GroupStatus aStatus = pRsbDesc->mGroups[theGroupId].GetStatus();
	if (aStatus == RESIDENT)
		return GetTotalBytesForGroup(pRsbDesc->mBaseIndex + theGroupId);

	if (aStatus == NOT_RESIDENT || aStatus == DELETING)
		return 0;

	for (ResStreamsLoadList::iterator anItr = mLoadingQueue.begin(); anItr != mLoadingQueue.end(); ++anItr)
	{
		ResStreamsLoadDesc* aDesc = *anItr;
		if (aDesc->group == &pRsbDesc->mGroups[theGroupId])
			return aDesc->curGPUDecompBytes + aDesc->curResidentDecompBytes + aDesc->curTransientDecompBytes;
	}

	return 0;
}

uint32 ResStreamsManager::GetDiscSpaceForGroup(RSBDesc* pRsbDesc, uint32 theGroupId)
{
	if (!pRsbDesc)
		return -1;

	return pRsbDesc->mGroups[theGroupId].mDesc->file_size;
}

PFILE* ResStreamsManager::GetPakFileFromResidentBuffer(uint32 theGroupId, const std::string& theFileName)
{
	uint8* aBuffer;
	uint32 aSize;
	if (!GetResidentFileBuffer(theGroupId, theFileName, &aBuffer, &aSize))
		return NULL;

	PFILE* aFile = new PFILE;
	aFile->mRecord = NULL;
	aFile->mFile = NULL;
	aFile->mBuffer = aBuffer;
	aFile->mSize = aSize;
	aFile->mBufferOwner = false;
	aFile->mPointer = 0;
	return aFile;
}

uint32 ResStreamsManager::LookupGroup(const std::string& theGroupName)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
		{
			uint32* aCompositeId = (uint32*)aRsbDesc->mCompositeNameToIdIndex.Find(theGroupName.c_str());
			if (aCompositeId)
				return MAKE_COMPOSITE_GROUP(*aCompositeId + aRsbDesc->mBaseIndex);

			uint32* aGroupId = (uint32*)aRsbDesc->mGroupNameToIdIndex.Find(theGroupName.c_str());
			if (aGroupId)
				return *aGroupId + aRsbDesc->mBaseIndex;
		}
	}

	return UNKNOWN_GROUP;
}

int ResStreamsManager::LookupGroupIndex(const std::string& theGroupName)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
		{
			uint32* aCompositeId = (uint32*)aRsbDesc->mCompositeNameToIdIndex.Find(theGroupName.c_str());
			if (aCompositeId)
				return *aCompositeId + aRsbDesc->mBaseIndex;

			uint32* aGroupId = (uint32*)aRsbDesc->mGroupNameToIdIndex.Find(theGroupName.c_str());
			if (aGroupId)
				return *aGroupId + aRsbDesc->mBaseIndex;
		}
	}

	return -1;
}

bool ResStreamsManager::IsInitialized(const std::string& theRsbName)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc && aRsbDesc->mRsbName == theRsbName)
			return true;
	}

	return false;
}

bool ResStreamsManager::HasGlobalFileIndex()
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (!aRsbDesc)
			return false;
		if (!aRsbDesc->mFileToGroupIndex.Initialized())
			return false;
	}

	return true;
}

uint32 ResStreamsManager::GetLoadedGroupForFile(const std::string& theFileName)
{
	uint32 aGroup;
	if (GetLoadedFileData(theFileName, aGroup))
		return aGroup;

	return UNKNOWN_GROUP;
}

bool ResStreamsManager::GetImage(uint32 theGroupId, const std::string& theFileName, Image** theImage)
{
	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	if (!aRsbDesc)
		return false;

	ResStreamFileGPULocationInfo* aLocationInfo;
	if (theGroupId == UNKNOWN_GROUP)
		aLocationInfo = (ResStreamFileGPULocationInfo*)GetLoadedFileData(theFileName, theGroupId);
	else
		aLocationInfo = (ResStreamFileGPULocationInfo*)aRsbDesc->mGroups[aLocalId].GetFileIndexData(theFileName);

	if (!aLocationInfo)
	{
		OutputDebugStrF("Couldn't load image %s\n", theFileName.c_str());
		return false;
	}

	if (aLocationInfo->res_type != RESSTREAM_GPU_TRANSFER)
		return false;

	ResStreamTextureDescriptor* aTexDesc = aRsbDesc->mGroups[aLocalId].GetTextureDescriptor(aLocationInfo->texture_index);
	DeviceImage* anImage = mApp->mResStreamsDriver->GetImageFromResStream(theFileName, aRsbDesc->mGroups[aLocalId].GetRenderData(aLocationInfo->texture_index), NULL, aLocationInfo, aTexDesc);
	*theImage = anImage;
	return anImage != NULL;
}

uint32 ResStreamsManager::GetGroupForFile(const std::string& theFileName, bool inCheckLoadedGroupsFirst, bool inEnsureGroupLoaded)
{
	int aGroup = UNKNOWN_GROUP;
	if (inCheckLoadedGroupsFirst)
	{
		aGroup = GetLoadedGroupForFile(theFileName);
		if (aGroup != UNKNOWN_GROUP)
			return aGroup;
	}

	if (!HasGlobalFileIndex())
		return UNKNOWN_GROUP;

	char aFileName[1024];
	strcpy(aFileName, theFileName.c_str());
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (!aDesc)
			continue;

		uint32* aEntry = (uint32*)aDesc->mFileToGroupIndex.Find(aFileName);
		if (aEntry)
		{
			aGroup = *aEntry + aDesc->mBaseIndex;
			if (aGroup == UNKNOWN_GROUP)
				break;
			if (inEnsureGroupLoaded && !IsGroupLoaded(aGroup))
			{
				ForceLoadGroup(aGroup, theFileName);
				if (!IsGroupLoaded(aGroup))
				{
					OutputDebugStrF("ResStreamsManager::GetGroupForFile: Failed to load group %d for file %s\n", aGroup, theFileName.c_str());
					OutputDebugStrF("  You are probably out of slots in your RSB pool for group '%d'\n", aGroup);
				}
			}
			return aGroup;
		}
	}

	return UNKNOWN_GROUP;
}

ResStreamsLoadDesc* ResStreamsManager::FindNextGroupToLoad()
{
	for (ResStreamsLoadList::iterator anItr = mLoadingQueue.begin(); anItr != mLoadingQueue.end(); ++anItr)
	{
		ResStreamsLoadDesc* aDesc = *anItr;
		if (!aDesc->loading)
			return aDesc;
	}

	return NULL;
}

void ResStreamsManager::StartLoadNextGroup()
{
	if (!mApp->IsMainThread())
		return;

	ResStreamsLoadDesc* aDesc = FindNextGroupToLoad();
	if (!aDesc)
		return;

	aDesc->loading = true;
	if (aDesc->want_resident_data)
		StartResidentDataLoad(aDesc);
	else if (aDesc->want_gpu_data)
		StartGPUDataLoad(aDesc);
}

void ResStreamsManager::OnResidentDataFinished(ResStreamsLoadDesc* theLoadDesc)
{
	ResStreamGroupHeader* aHeader = (ResStreamGroupHeader*)theLoadDesc->pool->GetResidentDataMemory(theLoadDesc->instance);
	theLoadDesc->group->InitGroupStream(aHeader, theLoadDesc->instance);
	theLoadDesc->resident_loaded = true;
}

bool ResStreamsManager::StartResidentDataLoad(ResStreamsLoadDesc* theLoadDesc)
{
	theLoadDesc->pool->Allocate();
	mApp->mResStreamsDriver->AttachGroupToPool(theLoadDesc->pool, theLoadDesc->instance, theLoadDesc->pool->mPrevOccupant[theLoadDesc->instance], theLoadDesc->group);
	uint32 anInstance = theLoadDesc->instance;
	theLoadDesc->pool->mPrevOccupant[anInstance] = theLoadDesc->group;
	int* aPrevOccupantIndex = theLoadDesc->pool->mPrevOccupantIndex;
	aPrevOccupantIndex[anInstance] = LookupGroupIndex(theLoadDesc->group->mName);
	theLoadDesc->group->StartLoad();
	ResStreamsGroup* aLoadGroup = theLoadDesc->group;
	aLoadGroup->mLoadStartTime = SexyTime();
	theLoadDesc->group->mDiskIOStartTime = SexyTime();
	std::string aGroupName = theLoadDesc->group->mName;
	theLoadDesc->file->DirectSeek(theLoadDesc->group->mFileLocation);
	if (theLoadDesc->group->mDesc->data_resident_file_size + theLoadDesc->group->mDesc->data_common_size != 0)
	{
		IResStreamsDriver::Task* aTask = mApp->mResStreamsDriver->CreateReadTaskWithoutBuffer(theLoadDesc->file, (uint8*)theLoadDesc->pool->GetResidentDataMemory(theLoadDesc->instance), theLoadDesc->group->mDesc->data_resident_file_size + theLoadDesc->group->mDesc->data_common_size, theLoadDesc->group->mFileLocation);
		aTask->SetAuxData(0x1001);
		aTask->SetAuxPtr(theLoadDesc);
		mPendingTasks.push_back(aTask);
	}
	return true;
}

bool ResStreamsManager::StartGPUDataLoad(ResStreamsLoadDesc* theLoadDesc)
{
	if (theLoadDesc->group->mDesc->data_gpu_file_size == 0)
	{
		theLoadDesc->gpu_data_loaded = true;
		StartLoadNextGroup();
		return false;
	}

	theLoadDesc->curGPUReadBytes = 0;
	theLoadDesc->curGPUDecompBytes = 0;
	theLoadDesc->numBytesInHoldoverTile = 0;
	theLoadDesc->curTexture = 0;
	theLoadDesc->curTile = 0;
	if ((int)theLoadDesc->group->GetNumTextures() > 0)
	{
		ResStreamTextureDescriptor* aTexDesc = theLoadDesc->group->GetTextureDescriptor(0);
		uint32 aDataSize = mApp->mResStreamsDriver->GetFileDataSizeForTexture(aTexDesc);
		theLoadDesc->tileSize = mApp->mResStreamsDriver->GetGPUTileSizeForTexture(aTexDesc);
		theLoadDesc->numTilesToDecode = aDataSize / theLoadDesc->tileSize;
		Align(aDataSize, 4096);
		theLoadDesc->numTilesToRead = aDataSize / theLoadDesc->tileSize;
	}

	std::string aGroupName = theLoadDesc->group->mName;
	theLoadDesc->file->DirectSeek((long)theLoadDesc->group->mDesc->data_gpu_location + theLoadDesc->group->mFileLocation);
	IResStreamsDriver::Task* aTask;
	uint32 anAuxData;
	if (theLoadDesc->group->mDesc->compression_type != 0)
	{
		uint32 aReadSize = eastl::min_alt(theLoadDesc->group->mDesc->data_gpu_file_size, mApp->mResStreamsDriver->GetReadBufferSize());
		aTask = mApp->mResStreamsDriver->CreateReadTask(theLoadDesc->file, aReadSize);
		anAuxData = 0x2002;
	}
	else
	{
		uint32 aReadSize = eastl::min_alt(theLoadDesc->group->mDesc->data_gpu_file_size, mApp->mResStreamsDriver->GetReadBufferSize());
		aTask = mApp->mResStreamsDriver->CreateReadTask(theLoadDesc->file, aReadSize);
		anAuxData = 0x1002;
	}
	aTask->SetAuxData(anAuxData);
	aTask->SetAuxPtr(theLoadDesc);
	mPendingTasks.push_back(aTask);
	return true;
}

void ResStreamsManager::OnAdvanceTiles(ResStreamsLoadDesc* theLoadDesc)
{
	if (theLoadDesc->curTile >= theLoadDesc->numTilesToRead)
	{
		theLoadDesc->curTile = 0;
		theLoadDesc->curTexture++;
		if (theLoadDesc->curTexture < theLoadDesc->group->GetNumTextures())
		{
			ResStreamTextureDescriptor* aTexDesc = theLoadDesc->group->GetTextureDescriptor(theLoadDesc->curTexture);
			uint32 aDataSize = mApp->mResStreamsDriver->GetFileDataSizeForTexture(aTexDesc);
			theLoadDesc->tileSize = mApp->mResStreamsDriver->GetGPUTileSizeForTexture(aTexDesc);
			theLoadDesc->numTilesToDecode = aDataSize / theLoadDesc->tileSize;
			Align(aDataSize, 4096);
			theLoadDesc->numTilesToRead = aDataSize / theLoadDesc->tileSize;
		}
	}
}

void ResStreamsManager::KickOffDecodeTask(void* taskPtr)
{
	IResStreamsDriver::Task* aTask = (IResStreamsDriver::Task*)taskPtr;
	ResStreamsLoadDesc* aLoadDesc = (ResStreamsLoadDesc*)aTask->GetAuxPtr();
	uint32 aBytesRead = aTask->GetNumBytesRead();
	uint32 aOffset = 0;

	if (aLoadDesc->numBytesInHoldoverTile != 0)
	{
		uint8* aSrc = (uint8*)aTask->GetOutBuffer()->GetPtr();
		uint32 aTileRemaining = aLoadDesc->tileSize - aLoadDesc->numBytesInHoldoverTile;
		aOffset = eastl::min_alt(aTileRemaining, aBytesRead);
		memcpy((uint8*)aLoadDesc->mHoldoverBuffer->GetPtr() + aLoadDesc->numBytesInHoldoverTile, aSrc, aOffset);
		aLoadDesc->numBytesInHoldoverTile += aOffset;
		if (aOffset & 3)
		{
			memmove(aTask->GetOutBuffer()->GetPtr(), (uint8*)aTask->GetOutBuffer()->GetPtr() + aOffset, aBytesRead - aOffset);
			aBytesRead -= aOffset;
			aOffset = 0;
		}

		if (aLoadDesc->numBytesInHoldoverTile >= aLoadDesc->tileSize)
		{
			ResStreamTextureDescriptor* aTexDesc = aLoadDesc->group->GetTextureDescriptor(aLoadDesc->curTexture);
			GLuint aTexRef = aLoadDesc->group->GetTextureReference(aLoadDesc->curTexture);
			GLuint aTexMultiRef = aLoadDesc->group->GetTextureMultiReference(aLoadDesc->curTexture);
			if (aLoadDesc->curTile < aLoadDesc->numTilesToDecode)
			{
				IResStreamsDriver::Task* aNewTask = mApp->mResStreamsDriver->CreateDecodeTask(aLoadDesc->mHoldoverBuffer, 0, aTexDesc, aTexRef, aTexMultiRef, aLoadDesc->curTile, 1);
				aNewTask->SetAuxData(0x2002);
				aNewTask->SetAuxPtr(aLoadDesc);
				aLoadDesc->numOutstandingDecodes++;
				mPendingTasks.push_back(aNewTask);
			}
			aLoadDesc->mHoldoverBuffer = NULL;
			aLoadDesc->numBytesInHoldoverTile = 0;
			aLoadDesc->curTile++;
			OnAdvanceTiles(aLoadDesc);
		}
	}

	if (aOffset < aBytesRead)
	{
		uint32 aNumTiles = (aBytesRead - aOffset) / aLoadDesc->tileSize;
		while (aNumTiles != 0)
		{
			uint32 aTilesLeft = aLoadDesc->numTilesToRead - aLoadDesc->curTile;
			uint32 aCount = eastl::min_alt(aNumTiles, aTilesLeft);
			uint32 aAligned = aCount;
			while (((aAligned * aLoadDesc->tileSize) & 3) && aAligned > 1)
				aAligned--;
			if (aAligned == 1)
			{
				memmove(aTask->GetOutBuffer()->GetPtr(), (uint8*)aTask->GetOutBuffer()->GetPtr() + aOffset, aBytesRead - aOffset);
				aBytesRead = aBytesRead - aOffset;
				aOffset = 0;
				aAligned = aCount;
			}
			else if (aOffset & 3)
			{
				memmove(aTask->GetOutBuffer()->GetPtr(), (uint8*)aTask->GetOutBuffer()->GetPtr() + aOffset, aBytesRead - aOffset);
				aBytesRead = aBytesRead - aOffset;
				aOffset = 0;
			}

			ResStreamTextureDescriptor* aTexDesc = aLoadDesc->group->GetTextureDescriptor(aLoadDesc->curTexture);
			GLuint aTexRef = aLoadDesc->group->GetTextureReference(aLoadDesc->curTexture);
			GLuint aTexMultiRef = aLoadDesc->group->GetTextureMultiReference(aLoadDesc->curTexture);
			if (aLoadDesc->curTile < aLoadDesc->numTilesToDecode)
			{
				uint32 aDecodeCount = aAligned;
				if (aLoadDesc->curTile + aAligned >= aLoadDesc->numTilesToDecode)
					aDecodeCount = aLoadDesc->numTilesToDecode - aLoadDesc->curTile;
				IResStreamsDriver::Task* aNewTask = mApp->mResStreamsDriver->CreateDecodeTask(aTask->GetOutBuffer(), aOffset, aTexDesc, aTexRef, aTexMultiRef, aLoadDesc->curTile, aDecodeCount);
				aNewTask->SetAuxData(0x2002);
				aNewTask->SetAuxPtr(aLoadDesc);
				aLoadDesc->numOutstandingDecodes++;
				mPendingTasks.push_back(aNewTask);
			}
			aLoadDesc->curTile += aAligned;
			aOffset += aAligned * aLoadDesc->tileSize;
			OnAdvanceTiles(aLoadDesc);
			aNumTiles = (aBytesRead - aOffset) / aLoadDesc->tileSize;
		}
	}
	if (aOffset < aBytesRead)
	{
		uint8* aSrc = (uint8*)aTask->GetOutBuffer()->GetPtr();
		if (!aLoadDesc->mHoldoverBuffer)
			aLoadDesc->mHoldoverBuffer = mApp->mResStreamsDriver->GetFreeHoldoverBuffer();
		memcpy(aLoadDesc->mHoldoverBuffer->GetPtr(), aSrc + aOffset, aBytesRead - aOffset);
		aLoadDesc->numBytesInHoldoverTile += aBytesRead - aOffset;
	}
}

void ResStreamsManager::OnTaskFinished(void* taskPtr)
{
	IResStreamsDriver::Task* aTask = (IResStreamsDriver::Task*)taskPtr;
	ResStreamsLoadDesc* aLoadDesc = (ResStreamsLoadDesc*)aTask->GetAuxPtr();
	switch (aTask->GetType())
	{
	case IResStreamsDriver::TASK_READDISK:
	{
		uint32 anAuxData = aTask->GetAuxData();
		if (anAuxData & 1)
		{
			OnResidentDataFinished(aLoadDesc);
			StartGPUDataLoad(aLoadDesc);
		}
		else if (anAuxData & 2)
		{
			aLoadDesc->curGPUReadBytes += aTask->GetNumBytesRead();
			if (aLoadDesc->group->mDesc->compression_type != 0)
			{
				IResStreamsDriver::Task* aNewTask = mApp->mResStreamsDriver->CreateDecompressTask(aTask->GetOutBuffer(), aTask->GetNumBytesRead(), !aLoadDesc->started_gpu_decompress);
				aLoadDesc->started_gpu_decompress = true;
				aNewTask->SetAuxData(0x2002);
				aNewTask->SetAuxPtr(aLoadDesc);
				mPendingTasks.push_back(aNewTask);
				ExecuteTasks();
			}
			else
			{
				KickOffDecodeTask(aTask);
			}

			if (aLoadDesc->curGPUReadBytes < aLoadDesc->group->mDesc->data_gpu_file_size)
			{
				std::string aGroupName = aLoadDesc->group->mName;
				IResStreamsDriver::Task* aNewTask;
				uint32 anAuxData;
				if (aLoadDesc->group->mDesc->compression_type != 0)
				{
					uint32 aReadSize = eastl::min_alt(aLoadDesc->group->mDesc->data_gpu_file_size - aLoadDesc->curGPUReadBytes, mApp->mResStreamsDriver->GetReadBufferSize());
					aNewTask = mApp->mResStreamsDriver->CreateReadTask(aLoadDesc->file, aReadSize);
					anAuxData = 0x2002;
				}
				else
				{
					uint32 aReadSize = eastl::min_alt(aLoadDesc->group->mDesc->data_gpu_file_size - aLoadDesc->curGPUReadBytes, mApp->mResStreamsDriver->GetReadBufferSize());
					aNewTask = mApp->mResStreamsDriver->CreateReadTask(aLoadDesc->file, aReadSize);
					anAuxData = 0x1002;
				}
				aNewTask->SetAuxData(anAuxData);
				aNewTask->SetAuxPtr(aLoadDesc);
				mPendingTasks.push_back(aNewTask);
				ExecuteTasks();
			}
			else
			{
				StartLoadNextGroup();
			}
		}
		break;
	}
	case IResStreamsDriver::TASK_DECOMPRESS:
	{
		uint32 anAuxData = aTask->GetAuxData();
		if (anAuxData & 1)
		{
		}
		else if (anAuxData & 2)
		{
			aLoadDesc->curGPUDecompBytes += aTask->GetNumBytesRead();
			if (!aTask->DidFinishDecompression())
			{
				IResStreamsDriver::Task* aNewTask = mApp->mResStreamsDriver->CreateDecompressTask(aTask->GetInBuffer(), aTask);
				aNewTask->SetAuxData(0x2002);
				aNewTask->SetAuxPtr(aLoadDesc);
				mPendingTasks.push_back(aNewTask);
				ExecuteTasks();
			}
			KickOffDecodeTask(aTask);
		}
		break;
	}
	case IResStreamsDriver::TASK_DECODE:
		if (aTask->GetAuxData() & 2)
		{
			aLoadDesc->numOutstandingDecodes--;
			if (aLoadDesc->curTexture >= aLoadDesc->group->GetNumTextures() && aLoadDesc->numOutstandingDecodes == 0)
				OnGPUDataFinished(aLoadDesc);
		}
		break;
	}
}

void ResStreamsManager::Update()
{
	if (mApp->mShutdown)
		return;

	if (!mLoadingQueueCritSect.TryLock())
		return;

	bool isMainThread = mApp->IsMainThread();
	for (int i = 0; i < 5; i++)
	{
		if (mPendingTasks.empty() && mExecutedTasks.empty() && FindNextGroupToLoad() && !mLoadingQueue.empty())
		{
			StartLoadNextGroup();
		}

		RSTaskList::iterator anItr = mPendingTasks.begin();
		while (anItr != mPendingTasks.end())
		{
			IResStreamsDriver::Task* aTask = (IResStreamsDriver::Task*)*anItr;
			if (aTask->CanExecute() && (isMainThread || aTask->CanExecuteOffMainThread()))
			{
				anItr = mPendingTasks.erase(anItr);
				aTask->Execute();
				mExecutedTasks.push_back(aTask);
			}
			else
			{
				anItr++;
			}
		}

		anItr = mExecutedTasks.begin();
		while (anItr != mExecutedTasks.end())
		{
			IResStreamsDriver::Task* aTask = (IResStreamsDriver::Task*)*anItr;
			aTask->Update();
			if (aTask->IsDone())
			{
				if (aTask->HasError())
				{
					mHasError = true;
					mLoadingQueueCritSect.Unlock();
					return;
				}
				OnTaskFinished(aTask);
				anItr = mExecutedTasks.erase(anItr);
				aTask->Finish();
				delete aTask;
			}
			else
			{
				anItr++;
			}
		}

		ResStreamsLoadList::iterator aLoadItr = mLoadingQueue.begin();
		while (aLoadItr != mLoadingQueue.end())
		{
			ResStreamsLoadDesc* aLoadDesc = *aLoadItr;
			if (aLoadDesc->IsFinished())
			{
				aLoadDesc->group->mStatus = RESIDENT;
				if (aLoadDesc->report_load_stats)
				{
					aLoadDesc->group->mTotalLoadTime = SexyTime() - aLoadDesc->group->mLoadStartTime;
				}
				aLoadItr = mLoadingQueue.erase(aLoadItr);
				delete aLoadDesc;
			}
			else
			{
				aLoadItr++;
			}
		}
	}

	mIsIdle = mLoadingQueue.empty();
	mLoadingQueueCritSect.Unlock();
}

ResStreamCompositeDescriptor* ResStreamsManager::GetComposite(uint32 theIndex)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		ResStreamHeader* aHeader = (ResStreamHeader*)aRsbDesc->mCommonBuffer;
		if (aRsbDesc->mBaseIndex + aHeader->v1.composites_count > theIndex)
			return (ResStreamCompositeDescriptor*)(aRsbDesc->mCommonBuffer + aHeader->v1.composites_location + (theIndex - aRsbDesc->mBaseIndex) * aHeader->v1.composites_size);
	}

	return NULL;
}

void ResStreamsManager::ClearRSB(const std::string& theRSBName)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc && aRsbDesc->mRsbName == theRSBName)
		{
			delete aRsbDesc;
			mRsbList.erase(anItr);
			return;
		}
	}
}

void ResStreamsManager::Clear()
{
	mLoadingQueue.clear();
	mPendingTasks.clear();
	mExecutedTasks.clear();
	mIsIdle = true;
	mHasError = false;

	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
			delete aRsbDesc;
	}

	mRsbList.clear();
	mBaseIndex = 0;
}

bool ResStreamsManager::NeedDecompressRsb(const std::string& theFileName, const std::string& PhonePath, const std::string& SDCardPath)
{
	if (!mApp->mResStreamsDriver)
	{
		OutputDebugStrF("ResStreamsManager::InitializeWithRSB mResStreamsDriver\n");
		return false;
	}

	std::string aTag = ".tag";
	std::string aRsbPath = mApp->mFileDriver->GetLoadDataPath() + theFileName + aTag;
	std::string aPhonePath = PhonePath;
	std::string aSDCardPath = SDCardPath;
	if (aPhonePath == "")
		aPhonePath = Android::Resources::GetUserDataFolder((Sexy::AndroidAppDriver*)mApp);
	if (aSDCardPath == "")
		aSDCardPath = Android::Resources::GetExternalFilesDirectory((Sexy::AndroidAppDriver*)mApp);

	if (!gSexyAppBase->mFileDriver->FileExists(aRsbPath, NULL))
		return false;
	if (!aPhonePath.empty() && !CheckFileTag(aRsbPath, aPhonePath + "/" + theFileName + aTag + ".smf"))
		return false;
	if (aSDCardPath.empty())
		return true;
	return CheckFileTag(aRsbPath, aSDCardPath + "/" + theFileName + aTag + ".smf");
}

void ResStreamsManager::CreateRSBinLocalPath(const std::string& PhonePath, const std::string& SDCardPath, const std::string& RSBFileName, const Buffer* pRSBBuffer, long i_phoneBlockFree, long i_phoneBlockSize, long i_sdcardBlockFree, long i_sdcardBlockSize)
{
	std::string aBasePath = mApp->mFileDriver->GetLoadDataPath();
	std::string aPhonePath = PhonePath;
	std::string aSDCardPath = SDCardPath;
	std::string aRsbPath = "";

	bool aNeedDecompress = true;
	if (!aPhonePath.empty() && gSexyAppBase->mFileDriver->FileExists(aSDCardPath + "/" + RSBFileName + ".smf", NULL))
	{
		aRsbPath = aPhonePath + "/" + RSBFileName + ".smf";
		aNeedDecompress = false;
	}
	else if (!aSDCardPath.empty() && gSexyAppBase->mFileDriver->FileExists(aSDCardPath + "/" + RSBFileName + ".smf", NULL))
	{
		aRsbPath = aSDCardPath + "/" + RSBFileName + ".smf";
		aNeedDecompress = false;
	}

	if (!aNeedDecompress)
	{
		OutputDebugStrF("tag Do not need decompress\n");
	}
	else
	{
		if (!pRSBBuffer)
		{
			OutputDebugStrF("tag ResStreamsManager::CreateRSBinLocalPath rsb failed. \n");
			while (!gSexyAppBase->mShutdown)
				SexySleep(10);
			return;
		}

		uint32 aSize = SizeForUncompress((uint8*)pRSBBuffer->GetDataPtr());
		long aNeedSize = aSize + 0x200000;
		std::string aTargetPath = "";
		if (!aPhonePath.empty())
		{
			long aNeedBlocks = aNeedSize / i_phoneBlockSize;
			OutputDebugStrF("tag ResStreamsManager::CreateRSBinLocalPath phone path = [%s], phone block free= [%d], phone block size=[%d], need block = [%d], need size = [%d] \n", aPhonePath.c_str(), i_phoneBlockFree, i_phoneBlockSize, aNeedBlocks, aNeedSize);
			if (aNeedBlocks <= i_phoneBlockFree)
				aTargetPath = aPhonePath;
		}
		if (aTargetPath.empty() && !aSDCardPath.empty())
		{
			long aNeedBlocks = aNeedSize / i_sdcardBlockSize;
			OutputDebugStrF("tag ResStreamsManager::CreateRSBinLocalPath sdcard path = [%s], sdcard block free= [%d], sdcard block size=[%d], need block = [%d], need size = [%d] \n", aSDCardPath.c_str(), i_sdcardBlockFree, i_sdcardBlockSize, aNeedBlocks, aNeedSize);
			if (aNeedBlocks <= i_sdcardBlockFree)
				aTargetPath = aSDCardPath;
		}

		if (aTargetPath.empty())
		{
			OutputDebugStrF("tag ResStreamsManager::CreateRSBinLocalPath targetPath is empty.\n");
			while (!gSexyAppBase->mShutdown)
				SexySleep(10);
			return;
		}

		aRsbPath = aTargetPath + "/" + RSBFileName + ".smf";
		OutputDebugStrF("tag ResourceManager::filePath  = %s\n", aRsbPath.c_str());
		uint8* aData = (uint8*)malloc(aSize);
		ZlibUncompressBuffer((uint8*)pRSBBuffer->GetDataPtr(), aData, pRSBBuffer->GetDataLen());
		bool aWritten = gSexyAppBase->WriteBytesToFile(aRsbPath, aData, aSize);
		free(aData);
		if (!aWritten)
		{
			OutputDebugStrF("tag****************WriteBytesToFile  %d \n", aWritten);
			while (!gSexyAppBase->mShutdown)
				SexySleep(10);
			return;
		}
	}
}

bool ResStreamsManager::InitializeWithRSB(const std::string& theFileName, const std::string& PhonePath, const std::string& SDCardPath, bool canIgnore)
{
	std::string aBasePath = mApp->mFileDriver->GetLoadDataPath();
	return AddRSB(aBasePath, theFileName, PhonePath, SDCardPath, canIgnore);
}

bool ResStreamsManager::ValidateGroupResources(int iGroupIdx)
{
	RSBDesc* aRsbDesc = NULL;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && aDesc->mBaseIndex + aDesc->mNumGroups > iGroupIdx)
		{
			aRsbDesc = aDesc;
			break;
		}
	}

	return mApp->mResStreamsDriver->ValidateGroupTextures(&aRsbDesc->mGroups[iGroupIdx - aRsbDesc->mBaseIndex]);
}

std::string ResStreamsManager::GetRSBPath(uint32 i_groupId)
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && i_groupId < aDesc->mBaseIndex + aDesc->mNumGroups)
			return aDesc->mRsbPath;
	}

	return GetRSBPath();
}

uint32 ResStreamsManager::GetTotalBytesForGroup(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return -1;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		uint32 aTotal = 0;
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
				aTotal += GetTotalBytesForGroup(aRsbDesc, aComposite->children[i].group_id);
		}

		return aTotal;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	return GetTotalBytesForGroup(aRsbDesc, aLocalId);
}

uint32 ResStreamsManager::GetDiscSpaceForGroup(uint32 theGroupId)
{
	uint32 aSpace = -1;
	if (theGroupId == UNKNOWN_GROUP)
		return aSpace;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		aSpace = 0;
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (aComposite->children[i].resolution <= 768)
				aSpace += GetDiscSpaceForGroup(aRsbDesc, aComposite->children[i].group_id);
		}

		return aSpace;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	return GetDiscSpaceForGroup(aRsbDesc, aLocalId);
}

uint32 ResStreamsManager::GetBytesLoadedForGroup(uint32 theGroupId)
{
	if (theGroupId == UNKNOWN_GROUP)
		return -1;

	if (IS_COMPOSITE_GROUP(theGroupId))
	{
		uint32 aCompositeId = GET_COMPOSITE_GROUP(theGroupId);
		RSBDesc* aRsbDesc = NULL;
		for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
		{
			RSBDesc* aDesc = *anItr;
			if (aDesc && aCompositeId < aDesc->mBaseIndex + aDesc->mNumGroups)
			{
				aRsbDesc = aDesc;
				break;
			}
		}

		ResStreamCompositeDescriptor* aComposite = GetComposite(aCompositeId);
		uint32 aTotal = 0;
		for (uint32 i = 0; i < aComposite->children_count; i++)
		{
			if (IsCompositeChildActive(aComposite->children[i]))
				aTotal += GetBytesLoadedForGroup(aRsbDesc, aComposite->children[i].group_id);
		}

		return aTotal;
	}

	RSBDesc* aRsbDesc = NULL;
	uint32 aLocalId = 0;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aDesc = *anItr;
		if (aDesc && theGroupId < aDesc->mBaseIndex + aDesc->mNumGroups)
		{
			aRsbDesc = aDesc;
			aLocalId = theGroupId - aDesc->mBaseIndex;
			break;
		}
	}

	return GetBytesLoadedForGroup(aRsbDesc, aLocalId);
}

uint8* ResStreamsManager::GetLoadedFileData(const std::string& theFileName, uint32& theGroup)
{
	theGroup = UNKNOWN_GROUP;
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (!aRsbDesc)
			continue;

		for (uint32 i = 0; i < aRsbDesc->mNumGroups; i++)
		{
			ResStreamsGroup* aGroup = &aRsbDesc->mGroups[i];
			if (aGroup->GetStatus() == RESIDENT && aGroup->mPool->mResidentBuffer)
			{
				uint8* aData = aGroup->GetFileIndexData(theFileName);
				if (aData)
				{
					theGroup = i + aRsbDesc->mBaseIndex;
					return aData;
				}
			}
		}
	}

	return NULL;
}

/////////////// Debug ///////////////

void ResStreamsManager::DebugDraw(Graphics* g, const Rect& aRegion)
{
	g->PushState();
	g->SetColor(Color(0x8f000000));
	g->FillRect(g->mClipRect);
	g->Translate(aRegion.mX, aRegion.mY);

	if (!sDebugTypeface)
		sDebugTypeface = PrimeText::Instance()->TypefaceDefault();

	uint64 aTotalTime = 0;
	DebugDrawText(g, _S("ResStreamsManager Debug View"), 10, 10, aRegion.mWidth - 10, -1);
	std::list<RSBDesc*>::iterator anItr = mRsbList.begin();
	for (; anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
		{
			for (uint32 i = 0; i < aRsbDesc->mNumPools; i++)
			{
				ResStreamsPool* aPool = &aRsbDesc->mPools[i];
				if (aPool->mAllocated)
				{
					for (uint32 j = 0; j < aPool->mNumInstances; j++)
					{
						ResStreamsGroup* aGroup = aPool->mOccupant[j];
						if (aGroup)
							aTotalTime += aGroup->mTotalLoadTime;
					}
				}
			}
		}
	}

	SexyString aText = StrFormat(_S("Total time (to load these groups): %ls ms"), UCommaSeparate((uint32)aTotalTime).c_str());
	DebugDrawText(g, aText, -10, 10, aRegion.mWidth, 1);
	g->SetColor(Color(Color::Black));
	g->FillRect(0, 18, aRegion.mWidth, 3);
	g->SetColor(Color(Color::White));
	g->FillRect(0, 19, aRegion.mWidth, 1);

	int aX = 10;
	int aY = 48;
	for (anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
		{
			for (uint32 i = 0; i < aRsbDesc->mNumPools; i++)
			{
				if (aRsbDesc->mPools[i].mAllocated)
				{
					g->SetColor(Color(Color::White));
					DebugDrawText(g, StringToSexyString(aRsbDesc->mPools[i].mName), aX, aY - 8, aRegion.mWidth, -1);
					for (uint32 j = 0; j < aRsbDesc->mPools[i].mNumInstances; j++)
					{
						int aBoxY = aY - 2 + j * 40;
						int aRowY = aBoxY + 2;

						g->SetColor(Color(Color::Black));
						g->DrawRect(aX - 2, aBoxY, 304, 44);
						g->SetColor(Color(Color::Black));
						g->DrawRect(aX, aRowY, 300, 40);
						g->SetColor(Color(Color::White));
						g->DrawRect(aX - 1, aBoxY + 1, 302, 42);
						ResStreamsGroup* aGroup = aRsbDesc->mPools[i].mOccupant[j];
						if (aGroup)
						{
							g->SetColor(Color(0xff008020));
							g->FillRect(aX, aRowY, 300, 40);
							if (aGroup->mStatus == RESIDENT)
								DebugDrawText(g, StrFormat(_S("Load Time: %ls ms"), UCommaSeparate(aGroup->mTotalLoadTime).c_str()), aX + 20, aBoxY + 30, aRegion.mWidth, -1);
						}
					}

					aY += aRsbDesc->mPools[i].mNumInstances * 40 + 32;
					if (i != aRsbDesc->mNumPools - 1 && aY + aRsbDesc->mPools[i + 1].mNumInstances * 40 + 32 > (uint32)aRegion.mHeight)
					{
						aX += 332;
						aY = 48;
					}
				}
			}
		}
	}

	g->PopState();
}

void ResStreamsManager::DebugDrawText(Graphics* g, SexyString text, int x, int y, int width, int justify)
{
	EA::Text::HAlignment aAlignment = EA::Text::kHALeft;
	if (justify == 1)
		aAlignment = EA::Text::kHARight;
	sDebugTypeface->DrawString_Line(g, (float)x, (float)y, (float)width, text, aAlignment, Color::Invalid, NULL);
}

/////////////// Lifecycle ///////////////

ResStreamsManager::RSBDesc::RSBDesc()
{
	mFile = NULL;
	mBaseIndex = -1;
	mCommonBuffer = NULL;
	mCommonSize = 0;
	mNumGroups = 0;
	mGroups = NULL;
	mNumPools = 0;
	mPools = NULL;
}

ResStreamsManager::RSBDesc::~RSBDesc()
{
	delete[] mCommonBuffer;
	delete[] mGroups;
	delete[] mPools;
}

ResStreamsManager::ResStreamsManager(SexyAppBase* theApp) :
	mRSBPath("")
{
	mApp = theApp;
	mIsIdle = true;
	mHasError = false;
	mbShouldForceReloadOnFocus = true;
	mRsbList.clear();
	mBaseIndex = 0;
}

ResStreamsManager::~ResStreamsManager()
{
	for (std::list<RSBDesc*>::iterator anItr = mRsbList.begin(); anItr != mRsbList.end(); ++anItr)
	{
		RSBDesc* aRsbDesc = *anItr;
		if (aRsbDesc)
			delete aRsbDesc;
	}

	mRsbList.clear();
}
