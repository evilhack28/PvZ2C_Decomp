//
//  Level.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/MemoryImage.h"

namespace Sexy
{

/////////////// Regions ///////////////

void MemoryImage::TriRep::Level::GetRegionTris(std::vector<Tri>& outTris, MemoryImage* inImage, const Rect& inSrcRect, bool inAllowRotation)
{
	if (mRegions.empty())
		return;
	if (mRegionWidth != inImage->mNumCols || mRegionHeight != inImage->mNumRows)
		return;

	int aCelWidth = inImage->mWidth / mRegionWidth;
	int aCelHeight = inImage->mHeight / mRegionHeight;
	if (inSrcRect.mWidth != aCelWidth || inSrcRect.mHeight != aCelHeight)
		return;

	int aCelX = inSrcRect.mX / aCelWidth;
	int aCelY = inSrcRect.mY / aCelHeight;
	if (aCelX < mRegionWidth && aCelY < mRegionHeight)
	{
		Region* aRegion = &mRegions[aCelX + mRegionWidth * aCelY];
		outTris = aRegion->mTris;
	}
}

MemoryImage::TriRep::Tri* MemoryImage::TriRep::Level::GetRegionTrisPtr(int& outTriCount, MemoryImage* inImage, const Rect& inSrcRect, bool inAllowRotation)
{
	if (mRegions.empty())
		return NULL;
	if (mRegionWidth != inImage->mNumCols || mRegionHeight != inImage->mNumRows)
		return NULL;

	int aCelWidth = inImage->mWidth / mRegionWidth;
	int aCelHeight = inImage->mHeight / mRegionHeight;
	if (inSrcRect.mWidth != aCelWidth || inSrcRect.mHeight != aCelHeight)
		return NULL;

	int aCelX = inSrcRect.mX / aCelWidth;
	int aCelY = inSrcRect.mY / aCelHeight;
	if (aCelX < mRegionWidth && aCelY < mRegionHeight)
	{
		Region* aRegion = &mRegions[aCelX + mRegionWidth * aCelY];
		outTriCount = aRegion->mTris.size();
		if (outTriCount)
			return &aRegion->mTris.front();
	}
	return NULL;
}

}
