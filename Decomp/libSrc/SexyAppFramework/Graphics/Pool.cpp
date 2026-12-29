//
//  Pool.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-29.
//

#include "SexyAppFramework/Common.h"
#include "SharedRenderTarget.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/DeviceImage.h"
#include "SexyAppFramework/Graphics.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

SharedRenderTarget::Pool::Pool()
{
}

SharedRenderTarget::Pool::~Pool()
{
	int anEntryCount = mEntries.size();
	for (int iEntry = 0; iEntry < anEntryCount; ++iEntry)
	{
		Entry* aEntry = &mEntries[iEntry];
		delete aEntry->mImage;
		if (aEntry->mScreenSurface != NULL)
			aEntry->mScreenSurface->Release();
	}
	mEntries.clear();
}

void SharedRenderTarget::Pool::Acquire(SharedRenderTarget& outTarget, int theWidth, int theHeight, uint32 theD3DFlags, const char* debugTag)
{
	int anEntryCount = mEntries.size();
	for (int iEntry = 0; iEntry < anEntryCount; iEntry++)
	{
		Entry* aEntry = &mEntries[iEntry];
		if (aEntry->mLockOwner)
			continue;
		if (aEntry->mImage->mWidth == theWidth && aEntry->mImage->mHeight == theHeight && aEntry->mImage->GetImageFlags() == theD3DFlags)
		{
			outTarget.mImage = aEntry->mImage;
			outTarget.mScreenSurface = aEntry->mScreenSurface;
			outTarget.mLockHandle = iEntry + 1;
			aEntry->mLockOwner = &outTarget;
			aEntry->mLockDebugTag = debugTag ? debugTag : "NULL";
			return;
		}
	}
	mEntries.push_back(Entry());
	Entry* aEntry = &mEntries.back();
	int iEntry = anEntryCount++;
	aEntry->mImage = new DeviceImage(gSexyAppBase);
	aEntry->mImage->AddImageFlags(theD3DFlags);
	aEntry->mImage->Create(theWidth, theHeight);
	aEntry->mImage->SetImageMode(false, false);
	aEntry->mImage->CreateRenderData();
	aEntry->mScreenSurface = NULL;
	Graphics g(aEntry->mImage);
	Graphics3D* g3D = g.Get3D();
	if (g3D)
		g3D->ClearColorBuffer(Color(0, 0, 0, 0));
	outTarget.mImage = aEntry->mImage;
	outTarget.mScreenSurface = aEntry->mScreenSurface;
	outTarget.mLockHandle = iEntry + 1;
	aEntry->mLockOwner = &outTarget;
	aEntry->mLockDebugTag = debugTag ? debugTag : "NULL";
}

void SharedRenderTarget::Pool::UpdateEntry(SharedRenderTarget& inTarget)
{
	if (inTarget.mLockHandle == 0)
		return;

	Entry* aEntry = &mEntries[inTarget.mLockHandle - 1];
	aEntry->mScreenSurface = inTarget.mScreenSurface;
}

void SharedRenderTarget::Pool::Unacquire(SharedRenderTarget& ioTarget)
{
	if (ioTarget.mLockHandle == 0)
		return;

	Entry* aEntry = &mEntries[ioTarget.mLockHandle - 1];
	ioTarget.mImage = NULL;
	ioTarget.mScreenSurface = NULL;
	ioTarget.mLockHandle = 0;
	aEntry->mLockOwner = NULL;
	aEntry->mLockDebugTag = "";
}

void SharedRenderTarget::Pool::InvalidateSurfaces()
{
	int anEntryCount = mEntries.size();
	for (int iEntry = 0; iEntry < anEntryCount; iEntry++)
	{
		Entry* aEntry = &mEntries[iEntry];
		if (aEntry->mScreenSurface)
		{
			aEntry->mScreenSurface->Release();
			aEntry->mScreenSurface = NULL;
		}
		if (aEntry->mLockOwner)
			aEntry->mLockOwner->mScreenSurface = NULL;
	}
}

void SharedRenderTarget::Pool::InvalidateDevice()
{
	std::vector<SharedRenderTarget*> aLockedSRTs;
	int anEntryCount = mEntries.size();
	for (int iEntry = 0; iEntry < anEntryCount; iEntry++)
	{
		Entry* aEntry = &mEntries[iEntry];
		if (aEntry->mImage)
			gSexyAppBase->Remove3DData(aEntry->mImage);
		if (aEntry->mLockOwner)
			aLockedSRTs.push_back(aEntry->mLockOwner);
	}
	for (int i = 0; i < (int)aLockedSRTs.size(); i++)
		aLockedSRTs[i]->Unlock();
	InvalidateSurfaces();
}

std::string SharedRenderTarget::Pool::GetInfoString()
{
	int aLockedCount = 0;
	int aFullSizeCount = 0;
	int aHalfSizeCount = 0;
	int aQuarterSizeCount = 0;
	int aOtherSizeCount = 0;
	int anEntryCount = mEntries.size();
	for (int iEntry = 0; iEntry < anEntryCount; iEntry++)
	{
		Entry* aEntry = &mEntries[iEntry];
		if (aEntry->mLockOwner)
			++aLockedCount;
		int aImgWidth = aEntry->mImage->mWidth;
		int aImgHeight = aEntry->mImage->mHeight;
		int aAppWidth = gSexyAppBase->mWidth;
		int aAppHeight = gSexyAppBase->mHeight;
		if (aImgWidth == aAppWidth && aImgHeight == aAppHeight)
			aFullSizeCount++;
		else if (aImgWidth == aAppWidth / 2 && aImgHeight == aAppHeight / 2)
			aHalfSizeCount++;
		else if (aImgWidth == aAppWidth / 4 && aImgHeight == aAppHeight / 4)
			aQuarterSizeCount++;
		else
			aOtherSizeCount++;
	}
	return StrFormat("Total:%d (%d Full, %d Half, %d Quarter, %d Other); Locked:%d", anEntryCount, aFullSizeCount, aHalfSizeCount, aQuarterSizeCount, aOtherSizeCount, aLockedCount);
}
