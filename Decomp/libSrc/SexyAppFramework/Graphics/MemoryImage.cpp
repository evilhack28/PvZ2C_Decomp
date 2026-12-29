//
//  MemoryImage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "drivers/app/android/JavaInterface.h"

#include "AtlasedImageStore.h"
#include "Graphics.h"
#include "IGraphicsDriver.h"
#include "MemoryImage.h"
#include "NativeDisplay.h"
#include "Quantize.h"
#include "RenderDevice.h"
#include "SexyAppBase.h"
#include "SWTri.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

MemoryImage::MemoryImage()
{
	mApp = gSexyAppBase;
	Init();
}

MemoryImage::MemoryImage(SexyAppBase* theApp)
{
	mApp = theApp;
	Init();
}

MemoryImage::MemoryImage(const MemoryImage& theMemoryImage) :
	Image(theMemoryImage),
	mBitsChangedCount(theMemoryImage.mBitsChangedCount),
	mForcedMode(theMemoryImage.mForcedMode),
	mHasTrans(theMemoryImage.mHasTrans),
	mHasAlpha(theMemoryImage.mHasAlpha),
	mIsVolatile(theMemoryImage.mIsVolatile),
	mPurgeBits(theMemoryImage.mPurgeBits),
	mWantPal(theMemoryImage.mWantPal),
	mDither16(theMemoryImage.mDither16),
	mBitsChanged(theMemoryImage.mBitsChanged),
	mApp(theMemoryImage.mApp)
{
	bool deleteBits = false;

	MemoryImage* aNonConstMemoryImage = (MemoryImage*) &theMemoryImage;

	if ((theMemoryImage.mBits == NULL) && (theMemoryImage.mColorTable == NULL))
	{
		aNonConstMemoryImage->GetBits();
		deleteBits = true;
	}

	if (theMemoryImage.mBits != NULL)
	{
		mBits = new uint32[mWidth*mHeight + 1];
		mBits[mWidth*mHeight] = MEMORYCHECK_ID;
		memcpy(mBits, theMemoryImage.mBits, (mWidth*mHeight + 1)*sizeof(uint32));
	}
	else
		mBits = NULL;

	if (deleteBits)
	{
		delete [] aNonConstMemoryImage->mBits;
		aNonConstMemoryImage->mBits = NULL;
	}

	if (theMemoryImage.mColorTable != NULL)
	{
		mColorTable = new uint32[256];
		memcpy(mColorTable, theMemoryImage.mColorTable, 256*sizeof(uint32));
	}
	else
		mColorTable = NULL;

	if (theMemoryImage.mColorIndices != NULL)
	{
		mColorIndices = new uchar[mWidth*mHeight];
		memcpy(mColorIndices, theMemoryImage.mColorIndices, mWidth*mHeight*sizeof(uchar));
	}
	else
		mColorIndices = NULL;

	if (theMemoryImage.mNativeAlphaData != NULL)
	{
		if (theMemoryImage.mColorTable == NULL)
		{
			mNativeAlphaData = new uint32[mWidth*mHeight];
			memcpy(mNativeAlphaData, theMemoryImage.mNativeAlphaData, mWidth*mHeight*sizeof(uint32));
		}
		else
		{
			mNativeAlphaData = new uint32[256];
			memcpy(mNativeAlphaData, theMemoryImage.mNativeAlphaData, 256*sizeof(uint32));
		}
	}
	else
		mNativeAlphaData = NULL;

	if (theMemoryImage.mRLAlphaData != NULL)
	{
		mRLAlphaData = new uchar[mWidth*mHeight];
		memcpy(mRLAlphaData, theMemoryImage.mRLAlphaData, mWidth*mHeight);
	}
	else
		mRLAlphaData = NULL;

	if (theMemoryImage.mRLAdditiveData != NULL)
	{
		mRLAdditiveData = new uchar[mWidth*mHeight];
		memcpy(mRLAdditiveData, theMemoryImage.mRLAdditiveData, mWidth*mHeight);
	}
	else
		mRLAdditiveData = NULL;

	mApp->AddMemoryImage(this);
}

MemoryImage::~MemoryImage()
{
	mApp->RemoveMemoryImage(this);

	delete [] mBits;
	delete [] mNativeAlphaData;
	delete [] mRLAlphaData;
	delete [] mRLAdditiveData;
	delete [] mColorIndices;
	delete [] mColorTable;
}

void MemoryImage::Init()
{
	mBits = NULL;
	mColorTable = NULL;
	mColorIndices = NULL;
	mNativeAlphaData = NULL;
	mRLAlphaData = NULL;
	mRLAdditiveData = NULL;
	mHasTrans = false;
	mHasAlpha = false;
	mBitsChanged = false;
	mForcedMode = false;
	mIsVolatile = false;
	mBitsChangedCount = 0;
	mPurgeBits = false;
	mWantPal = false;
	mDither16 = false;
	mApp->AddMemoryImage(this);
}

/////////////// Bits ///////////////

void MemoryImage::BitsChanged()
{
	mBitsChanged = true;
	mBitsChangedCount++;

	delete [] mNativeAlphaData;
	mNativeAlphaData = NULL;

	delete [] mRLAlphaData;
	mRLAlphaData = NULL;

	delete [] mRLAdditiveData;
	mRLAdditiveData = NULL;

	mNormalTriRep.mLevels.clear();
	mAdditiveTriRep.mLevels.clear();
}

void MemoryImage::CommitBits()
{
	if (mBitsChanged)
	{
		if (!mForcedMode)
		{
			if (mBits != NULL)
			{
				mHasTrans = false;
				mHasAlpha = false;

				int aSize = mWidth*mHeight;
				uint32* ptr = mBits;

				for (int i = 0; i < aSize; i++)
				{
					uchar anAlpha = (uchar) (*ptr++ >> 24);

					if (anAlpha == 0)
						mHasTrans = true;
					else if (anAlpha != 255)
						mHasAlpha = true;
				}
			}
			else if (mColorTable != NULL)
			{
				mHasTrans = false;
				mHasAlpha = false;

				int aSize = 256;
				uint32* ptr = mColorTable;

				for (int i = 0; i < aSize; i++)
				{
					uchar anAlpha = (uchar) (*ptr++ >> 24);

					if (anAlpha == 0)
						mHasTrans = true;
					else if (anAlpha != 255)
						mHasAlpha = true;
				}
			}
			else
			{
				mHasTrans = true;
				mHasAlpha = false;
			}
		}

		if (!mIsVolatile)
			BuildTriReps(true);

		mBitsChanged = false;
	}
}

void MemoryImage::SetImageMode(bool hasTrans, bool hasAlpha)
{
	mForcedMode = true;
	mHasTrans = hasTrans;
	mHasAlpha = hasAlpha;
}

void MemoryImage::SetVolatile(bool isVolatile)
{
	mIsVolatile = isVolatile;
}

void MemoryImage::PurgeBits()
{
	mPurgeBits = true;

	if (mApp->Is3DAccelerated())
	{
		if (GetRenderData() == NULL)
			return;
	}
	else
	{
		if ((mBits == NULL) && (mColorIndices == NULL))
			return;

		GetNativeAlphaData(gSexyAppBase->mGraphicsDriver->GetNativeDisplayInfo());
	}

	delete [] mBits;
	mBits = NULL;

	if (GetRenderData() != NULL)
	{
		delete [] mColorIndices;
		mColorIndices = NULL;

		delete [] mColorTable;
		mColorTable = NULL;
	}
}

void MemoryImage::DeleteSWBuffers()
{
	if ((mNativeAlphaData == NULL) && (mRLAdditiveData == NULL) && (mRLAlphaData == NULL)) return;
	if ((mBits == NULL) && (mColorIndices == NULL))
		GetBits();

	delete[] mNativeAlphaData;
	mNativeAlphaData = NULL;

	delete[] mRLAdditiveData;
	mRLAdditiveData = NULL;

	delete[] mRLAlphaData;
	mRLAlphaData = NULL;
}

void MemoryImage::Delete3DBuffers()
{
	mApp->Remove3DData(this);
}

void MemoryImage::DeleteExtraBuffers()
{
	DeleteSWBuffers();
	Delete3DBuffers();
}

void MemoryImage::ReInit()
{
	if (mWantPal)
		Palletize();

	if (mPurgeBits)
		PurgeBits();
}

void MemoryImage::DeleteNativeData()
{
	if ((mBits == NULL) && (mColorIndices == NULL))
		GetBits();

	delete [] mNativeAlphaData;
	mNativeAlphaData = NULL;

	delete [] mRLAdditiveData;
	mRLAdditiveData = NULL;
}

void MemoryImage::SetBits(uint32* theBits, int theWidth, int theHeight, bool commitBits)
{
	if (theBits != mBits)
	{
		delete [] mColorIndices;
		mColorIndices = NULL;

		delete [] mColorTable;
		mColorTable = NULL;

		if (theWidth != mWidth || theHeight != mHeight || mBits == NULL)
		{
			delete [] mBits;
			mBits = new uint32[theWidth*theHeight + 1];
			mWidth = theWidth;
			mHeight = theHeight;
		}
		memcpy(mBits, theBits, theWidth*theHeight*sizeof(uint32));
		mBits[mWidth*mHeight] = MEMORYCHECK_ID;

		BitsChanged();
		if (commitBits)
			CommitBits();
	}
}

void MemoryImage::Create(int theWidth, int theHeight)
{
	delete [] mBits;
	mBits = NULL;

	mWidth = theWidth;
	mHeight = theHeight;

	mHasTrans = true;
	mHasAlpha = true;

	BitsChanged();
}

uint32* MemoryImage::GetBits(int i_x, int i_y, int i_width, int i_height)
{
	int aFBO = Android::Graphics::GetGLViewSysFBO((AndroidAppDriver*)gSexyAppBase->mAppDriver);

	if (mBits == NULL)
	{
		int aSize = mWidth*mHeight;

		mBits = new uint32[aSize+1];
		mBits[aSize] = MEMORYCHECK_ID;

		if (mColorTable != NULL)
		{
			for (int i = 0; i < aSize; i++)
				mBits[i] = mColorTable[mColorIndices[i]];

			delete [] mColorIndices;
			mColorIndices = NULL;

			delete [] mColorTable;
			mColorTable = NULL;

			delete [] mNativeAlphaData;
			mNativeAlphaData = NULL;
		}
		else if (mNativeAlphaData != NULL)
		{
			NativeDisplay* aDisplay = gSexyAppBase->mGraphicsDriver->GetNativeDisplayInfo();

			const int rMask = aDisplay->mRedMask;
			const int gMask = aDisplay->mGreenMask;
			const int bMask = aDisplay->mBlueMask;

			const int rLeftShift = aDisplay->mRedShift + (aDisplay->mRedBits);
			const int gLeftShift = aDisplay->mGreenShift + (aDisplay->mGreenBits);
			const int bLeftShift = aDisplay->mBlueShift + (aDisplay->mBlueBits);

			uint32* aDestPtr = mBits;
			uint32* aSrcPtr = mNativeAlphaData;

			int aSize = mWidth*mHeight;
			for (int i = 0; i < aSize; i++)
			{
				uint32 val = *(aSrcPtr++);

				uint32 anAlpha = val >> 24;
				if (anAlpha == 0)
				{
					*(aDestPtr++) = 0;
					continue;
				}

				uchar r = ((((val & rMask) << 8) >> rLeftShift) * 255) / anAlpha;
				uchar g = ((((val & gMask) << 8) >> gLeftShift) * 255) / anAlpha;
				uchar b = ((((val & bMask) << 8) >> bLeftShift) * 255) / anAlpha;

				*(aDestPtr++) = (anAlpha << 24) | (r << 16) | (g << 8) | (b);
			}
		}
		else if ((GetRenderData() == NULL) || mApp->mGraphicsDriver->GetRenderDevice3D() == NULL || (!mApp->mGraphicsDriver->GetRenderDevice3D()->RecoverImageBitsFromRenderData(this, i_x, i_y, i_width, i_height, aFBO)))
		{
			MemoryImage* anAtlas = mAtlasImage ? mAtlasImage->AsMemoryImage() : NULL;
			if (anAtlas != NULL)
			{
				uint32* aSrc = anAtlas->GetBits() + (mAtlasStartY*anAtlas->mWidth + mAtlasStartX);
				uint32* aDest = mBits;
				for (int y = 0; y < mHeight; y++)
				{
					memcpy(aDest, aSrc, mWidth*sizeof(uint32));
					aSrc += anAtlas->mWidth;
					aDest += mWidth;
				}
			}
			else
				memset(mBits, 0, aSize*sizeof(uint32));
		}
	}

	return mBits;
}

void MemoryImage::FillRect(const Rect& theRect, const Color& theColor, int theDrawMode)
{
	uint32 src = theColor.ToInt();

	uint32* aBits = GetBits();

	int oldAlpha = src >> 24;

	if (oldAlpha == 0xFF)
	{
		for (int aRow = theRect.mY; aRow < theRect.mY+theRect.mHeight; aRow++)
		{
			uint32* aDestPixels = &aBits[aRow*mWidth+theRect.mX];

			for (int i = 0; i < theRect.mWidth; i++)
				*aDestPixels++ = src;
		}
	}
	else
	{
		for (int aRow = theRect.mY; aRow < theRect.mY+theRect.mHeight; aRow++)
		{
			uint32* aDestPixels = &aBits[aRow*mWidth+theRect.mX];

			for (int i = 0; i < theRect.mWidth; i++)
			{
				uint32 dest = *aDestPixels;

				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * oldAlpha) / 255;

				int newAlpha = 255 * oldAlpha / aNewDestAlpha;

				int oma = 256 - newAlpha;

				*(aDestPixels++) = (aNewDestAlpha << 24) |
					((((dest & 0xFF00FF) * oma + (src & 0xFF00FF) * newAlpha) >> 8) & 0xFF00FF) |
					((((dest & 0x00FF00) * oma + (src & 0x00FF00) * newAlpha) >> 8) & 0x00FF00);
			}
		}
	}

	BitsChanged();
}

void MemoryImage::FillScanLinesWithCoverage(RenderDevice::Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode, const uint8* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight)
{
	uint32* theBits = GetBits();
	uint32 src = theColor.ToInt();
	for (int i = 0; i < theSpanCount; ++i)
	{
		Span* aSpan = &theSpans[i];
		int x = aSpan->mX - theCoverX;
		int y = aSpan->mY - theCoverY;

		uint32* aDestPixels = &theBits[aSpan->mY*mWidth + aSpan->mX];
		const uint8* aCoverBits = &theCoverage[y*theCoverWidth+x];
		for (int w = 0; w < aSpan->mWidth; ++w)
		{
			int cover = *aCoverBits++ + 1;
			int a = (cover * theColor.mAlpha) >> 8;
			int oma;
			uint32 dest = *aDestPixels;

			if (a > 0)
			{
				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

				a = 255 * a / aNewDestAlpha;
				oma = 256 - a;
				*(aDestPixels++) = (aNewDestAlpha << 24) |
					((((dest & 0x0000FF) * oma + (src & 0x0000FF) * a) >> 8) & 0x0000FF) |
					((((dest & 0x00FF00) * oma + (src & 0x00FF00) * a) >> 8) & 0x00FF00) |
					((((dest & 0xFF0000) * oma + (src & 0xFF0000) * a) >> 8) & 0xFF0000);
			}
		}
	}
	BitsChanged();
}

void MemoryImage::ClearRect(const Rect& theRect)
{
	uint32* aBits = GetBits();

	for (int aRow = theRect.mY; aRow < theRect.mY+theRect.mHeight; aRow++)
	{
		uint32* aDestPixels = &aBits[aRow*mWidth+theRect.mX];

		for (int i = 0; i < theRect.mWidth; i++)
			*aDestPixels++ = 0;
	}

	BitsChanged();
}

void MemoryImage::Clear()
{
	uint32* ptr = GetBits();
	if (ptr != NULL)
	{
		for (int i = 0; i < mWidth*mHeight; i++)
			*ptr++ = 0;

		BitsChanged();
	}
}

void* MemoryImage::GetNativeAlphaData(NativeDisplay *theNative)
{
	if (mNativeAlphaData != NULL)
		return mNativeAlphaData;

	CommitBits();

	const int rRightShift = 16 + (8-theNative->mRedBits);
	const int gRightShift = 8 + (8-theNative->mGreenBits);
	const int bRightShift = 0 + (8-theNative->mBlueBits);

	const int rLeftShift = theNative->mRedShift;
	const int gLeftShift = theNative->mGreenShift;
	const int bLeftShift = theNative->mBlueShift;

	const int rMask = theNative->mRedMask;
	const int gMask = theNative->mGreenMask;
	const int bMask = theNative->mBlueMask;

	if (mColorTable == NULL)
	{
		uint32* aSrcPtr = GetBits();

		uint32* anAlphaData = new uint32[mWidth*mHeight];

		uint32* aDestPtr = anAlphaData;
		int aSize = mWidth*mHeight;
		for (int i = 0; i < aSize; i++)
		{
			uint32 val = *(aSrcPtr++);

			int anAlpha = val >> 24;

			uint32 r = (val >> rRightShift) & (rMask >> rLeftShift);
			uint32 g = (val >> gRightShift) & (gMask >> gLeftShift);
			uint32 b = (val >> bRightShift) & (bMask >> bLeftShift);

			*(aDestPtr++) =
				((((r * anAlpha + anAlpha) >> 8) << rLeftShift) & rMask) |
				((((g * anAlpha + anAlpha) >> 8) << gLeftShift) & gMask) |
				((((b * anAlpha + anAlpha) >> 8) << bLeftShift) & bMask) |
				(anAlpha << 24);
		}

		mNativeAlphaData = anAlphaData;
	}
	else
	{
		uint32* aSrcPtr = mColorTable;

		uint32* anAlphaData = new uint32[256];

		for (int i = 0; i < 256; i++)
		{
			uint32 val = *(aSrcPtr++);

			int anAlpha = val >> 24;

			uint32 r = ((val & 0xFF0000) * (anAlpha+1)) >> 8;
			uint32 g = ((val & 0x00FF00) * (anAlpha+1)) >> 8;
			uint32 b = ((val & 0x0000FF) * (anAlpha+1)) >> 8;

			anAlphaData[i] =
				(((r >> rRightShift) << rLeftShift) & rMask) |
				(((g >> gRightShift) << gLeftShift) & gMask) |
				(((b >> bRightShift) << bLeftShift) & bMask) |
				(anAlpha << 24);
		}

		mNativeAlphaData = anAlphaData;
	}

	return mNativeAlphaData;
}

uchar* MemoryImage::GetRLAlphaData()
{
	CommitBits();

	if (mRLAlphaData == NULL)
	{
		mRLAlphaData = new uchar[mWidth*mHeight];

		if (mColorTable == NULL)
		{
			uint32* aSrcPtr;
			if (mNativeAlphaData != NULL)
				aSrcPtr = mNativeAlphaData;
			else
				aSrcPtr = GetBits();

			uchar* aWPtr = mRLAlphaData;

			if (mWidth==1)
			{
				memset(aWPtr,1,mHeight);
			}
			else
			{
				for (int aRow = 0; aRow < mHeight; aRow++)
				{
					int aRCount = 1;
					int aRLCount = 1;

					int anAVal = *(aSrcPtr++) >> 24;
					int aLastAClass = (anAVal == 0) ? 0 : (anAVal == 255) ? 1 : 2;

					while (aRCount < mWidth)
					{
						aRCount++;

						anAVal = *(aSrcPtr++) >> 24;
						int aThisAClass = (anAVal == 0) ? 0 : (anAVal == 255) ? 1 : 2;

						if ((aThisAClass != aLastAClass) || (aRCount == mWidth))
						{
							if (aThisAClass == aLastAClass)
								aRLCount++;

							for (int i = aRLCount; i > 0; i--)
							{
								if (i >= 255)
									*aWPtr++ = 255;
								else
									*aWPtr++ = i;
							}

							if ((aRCount == mWidth) && (aThisAClass != aLastAClass))
								*aWPtr++ = 1;

							aLastAClass = aThisAClass;
							aRLCount = 1;
						}
						else
						{
							aRLCount++;
						}
					}
				}
			}
		}
		else
		{
			uchar* aSrcPtr = mColorIndices;
			uint32* aColorTable = mColorTable;

			uchar* aWPtr = mRLAlphaData;

			if (mWidth==1)
			{
				memset(aWPtr,1,mHeight);
			}
			else
			{
				for (int aRow = 0; aRow < mHeight; aRow++)
				{
					int aRCount = 1;
					int aRLCount = 1;

					int anAVal = aColorTable[*(aSrcPtr++)] >> 24;
					int aLastAClass = (anAVal == 0) ? 0 : (anAVal == 255) ? 1 : 2;

					while (aRCount < mWidth)
					{
						aRCount++;

						anAVal = aColorTable[*(aSrcPtr++)] >> 24;
						int aThisAClass = (anAVal == 0) ? 0 : (anAVal == 255) ? 1 : 2;

						if ((aThisAClass != aLastAClass) || (aRCount == mWidth))
						{
							if (aThisAClass == aLastAClass)
								aRLCount++;

							for (int i = aRLCount; i > 0; i--)
							{
								if (i >= 255)
									*aWPtr++ = 255;
								else
									*aWPtr++ = i;
							}

							if ((aRCount == mWidth) && (aThisAClass != aLastAClass))
								*aWPtr++ = 1;

							aLastAClass = aThisAClass;
							aRLCount = 1;
						}
						else
						{
							aRLCount++;
						}
					}
				}
			}
		}
	}

	return mRLAlphaData;
}

uchar* MemoryImage::GetRLAdditiveData(NativeDisplay *theNative)
{
	if (mRLAdditiveData == NULL)
	{
		if (mColorTable == NULL)
		{
			uint32* aBits = (uint32*) GetNativeAlphaData(theNative);

			mRLAdditiveData = new uchar[mWidth*mHeight];

			uchar* aWPtr = mRLAdditiveData;
			uint32* aRPtr = aBits;

			if (mWidth==1)
			{
				memset(aWPtr,1,mHeight);
			}
			else
			{
				for (int aRow = 0; aRow < mHeight; aRow++)
				{
					int aRCount = 1;
					int aRLCount = 1;

					int aLastAClass = (((*aRPtr++) & 0xFFFFFF) != 0) ? 1 : 0;

					while (aRCount < mWidth)
					{
						aRCount++;

						int aThisAClass = (((*aRPtr++) & 0xFFFFFF) != 0) ? 1 : 0;

						if ((aThisAClass != aLastAClass) || (aRCount == mWidth))
						{
							if (aThisAClass == aLastAClass)
								aRLCount++;

							for (int i = aRLCount; i > 0; i--)
							{
								if (i >= 255)
									*aWPtr++ = 255;
								else
									*aWPtr++ = i;
							}

							if ((aRCount == mWidth) && (aThisAClass != aLastAClass))
								*aWPtr++ = 1;

							aLastAClass = aThisAClass;
							aRLCount = 1;
						}
						else
						{
							aRLCount++;
						}
					}
				}
			}
		}
		else
		{
			uint32* aNativeColorTable = (uint32*) GetNativeAlphaData(theNative);

			mRLAdditiveData = new uchar[mWidth*mHeight];

			uchar* aWPtr = mRLAdditiveData;
			uchar* aRPtr = mColorIndices;

			if (mWidth==1)
			{
				memset(aWPtr,1,mHeight);
			}
			else
			{
				for (int aRow = 0; aRow < mHeight; aRow++)
				{
					int aRCount = 1;
					int aRLCount = 1;

					int aLastAClass = (((aNativeColorTable[*aRPtr++]) & 0xFFFFFF) != 0) ? 1 : 0;

					while (aRCount < mWidth)
					{
						aRCount++;

						int aThisAClass = (((aNativeColorTable[*aRPtr++]) & 0xFFFFFF) != 0) ? 1 : 0;

						if ((aThisAClass != aLastAClass) || (aRCount == mWidth))
						{
							if (aThisAClass == aLastAClass)
								aRLCount++;

							for (int i = aRLCount; i > 0; i--)
							{
								if (i >= 255)
									*aWPtr++ = 255;
								else
									*aWPtr++ = i;
							}

							if ((aRCount == mWidth) && (aThisAClass != aLastAClass))
								*aWPtr++ = 1;

							aLastAClass = aThisAClass;
							aRLCount = 1;
						}
						else
						{
							aRLCount++;
						}
					}
				}
			}
		}
	}

	return mRLAdditiveData;
}

bool MemoryImage::Palletize()
{
	CommitBits();

	if (mColorTable != NULL)
		return true;

	GetBits();

	if (mBits == NULL)
		return false;

	mColorIndices = new uchar[mWidth*mHeight];
	mColorTable = new uint32[256];

	if (!Quantize8Bit(mBits, mWidth, mHeight, mColorIndices, mColorTable))
	{
		delete [] mColorIndices;
		mColorIndices = NULL;

		delete [] mColorTable;
		mColorTable = NULL;

		mWantPal = false;

		return false;
	}

	delete [] mBits;
	mBits = NULL;

	delete [] mNativeAlphaData;
	mNativeAlphaData = NULL;

	mWantPal = true;

	return true;
}

/////////////// TriRep ///////////////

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

MemoryImage::TriRep::Level* MemoryImage::TriRep::GetLevelForScreenSpaceUsage(float inUsageFrac, bool inAllowRotation)
{
	if (mLevels.empty())
		return NULL;
	for (Level* level = &mLevels.back(); level >= &mLevels.front(); level--)
	{
		if (inUsageFrac > 0.001f)
			return level;
	}
	return NULL;
}

bool MemoryImage::BuildTriReps(bool inForceRebuild)
{
	if (mApp->mGraphicsDriver->GetRenderModeFlags() & IGraphicsDriver::RENDERMODEF_NoTriRep)
		return false;

	bool builtNormal = !mHasAlpha && !mHasTrans || BuildTriRep(&mNormalTriRep, false, inForceRebuild);
	bool builtAdditive = BuildTriRep(&mAdditiveTriRep, true, inForceRebuild);

	return builtNormal && builtAdditive;
}

/////////////// TriRepGenerator ///////////////

inline TriRepGenerator::CoverageGrid::CoverageGrid()
{
	mGrid = NULL;
	mGridWidth = 0;
	mGridHeight = 0;
}

inline TriRepGenerator::CoverageGrid::~CoverageGrid()
{
	if (mGrid)
		delete[] mGrid;
}

inline void TriRepGenerator::CoverageGrid::InitFromImage(Sexy::MemoryImage* inImage, Sexy::Rect* inSrcRect, int inGridWidth, int inGridHeight, bool inAdditive, float inMaxFillPct)
{
	if (inImage == NULL)
		return;

	int aImageWidth = inImage->mWidth;
	int aCelWidth = inSrcRect->mWidth;
	int aCelHeight = inSrcRect->mHeight;
	float aWidthStep = (float)inGridWidth / aCelWidth;
	float aHeightStep = (float)inGridHeight / aCelHeight;
	int aGridSize = inGridWidth * inGridHeight;
	uchar* aGrid = new uchar[aGridSize];
	memset(aGrid, 0, aGridSize);
	uint* ptr = &inImage->mBits[inSrcRect->mY * aImageWidth + inSrcRect->mX];
	int aExtraPitch = aImageWidth - aCelWidth;
	if (inAdditive)
	{
		float yAccum = 0.0f;
		for (int y = 0; y < aCelHeight; y++)
		{
			int yBase = (int)yAccum * inGridWidth;
			int yBaseAbove = (int)(yAccum - aHeightStep) * inGridWidth;
			int yBaseBelow = (int)(yAccum + aHeightStep) * inGridWidth;
			float xAccum = 0.0f;
			for (int x = 0; x < aCelWidth; x++)
			{
				uint anAlpha = *ptr >> 24;
				uint aColor = *ptr & 0xFFFFFF;
				if (aColor != 0 && anAlpha != 0)
				{
					aGrid[yBase + (int)xAccum] = 1;
					if (x > 0)
						aGrid[yBase + (int)(xAccum - aWidthStep)] = 1;
					if (x < aCelWidth - 1)
						aGrid[yBase + (int)(xAccum + aWidthStep)] = 1;
					if (y > 0)
						aGrid[yBaseAbove + (int)xAccum] = 1;
					if (y < aCelHeight - 1)
						aGrid[yBaseBelow + (int)xAccum] = 1;
				}
				ptr++;
				xAccum += aWidthStep;
			}
			ptr += aExtraPitch;
			yAccum += aHeightStep;
		}
	}
	else
	{
		float yAccum = 0.0f;
		for (int y = 0; y < aCelHeight; y++)
		{
			int yBase = (int)yAccum * inGridWidth;
			int yBaseAbove = (int)(yAccum - aHeightStep) * inGridWidth;
			int yBaseBelow = (int)(yAccum + aHeightStep) * inGridWidth;
			float xAccum = 0.0f;
			for (int x = 0; x < aCelWidth; x++)
			{
				if ((*ptr >> 24) != 0)
				{
					aGrid[yBase + (int)xAccum] = 1;
					if (x > 0)
						aGrid[yBase + (int)(xAccum - aWidthStep)] = 1;
					if (x < aCelWidth - 1)
						aGrid[yBase + (int)(xAccum + aWidthStep)] = 1;
					if (y > 0)
						aGrid[yBaseAbove + (int)xAccum] = 1;
					if (y < aCelHeight - 1)
						aGrid[yBaseBelow + (int)xAccum] = 1;
				}
				ptr++;
				xAccum += aWidthStep;
			}
			ptr += aExtraPitch;
			yAccum += aHeightStep;
		}
	}

	if (inGridHeight > 2)
	{
		uchar* aGridPtrAbove = aGrid;
		uchar* aGridPtr = aGrid + inGridWidth;
		uchar* aGridPtrBelow = aGrid + inGridWidth * 2;
		for (int i = 1; i < inGridHeight - 1; i++)
		{
			for (int j = 0; j < inGridWidth; j++)
			{
				if (!*aGridPtr && *aGridPtrAbove && *aGridPtrBelow)
					*aGridPtr = 1;
				aGridPtr++;
				aGridPtrAbove++;
				aGridPtrBelow++;
			}
		}
	}

	int aCheckFilledCount = 0;
	for (int i = 0; i < aGridSize; ++i)
		aCheckFilledCount += aGrid[i];
	float aCheckFilledPct = (float)aCheckFilledCount / aGridSize * 100.0f;
	if (aCheckFilledPct > inMaxFillPct)
	{
		delete[] aGrid;
		return;
	}

	mGrid = aGrid;
	mGridWidth = inGridWidth;
	mGridHeight = inGridHeight;
}

inline TriRepGenerator::SpanRow::Span::Span()
{
	mGroup = -1;
	mMonotoneOpen = true;
}

inline TriRepGenerator::PointGroup::BarGroup::Bar::Bar(int inStartX, int inEndX, int inY)
{
	mStartX = inStartX;
	mEndX = inEndX;
	mY = inY;
}

inline TriRepGenerator::PointGroup::BarGroup::BarGroup()
{
	mLastSpan = NULL;
}

inline void TriRepGenerator::PointGroup::InitChainHead(Point* inChainHead)
{
	inChainHead->mType = Point::PT_ChainHead;
	inChainHead->mChainNext = inChainHead->mChainPrev = inChainHead;
	inChainHead->mChainHead = NULL;
}

inline TriRepGenerator::PointGroup::PointGroup()
{
}

inline TriRepGenerator::PointGroup::~PointGroup()
{
	int aPointCount = mPoints.size();
	for (int i = 0; i < aPointCount; i++)
		delete mPoints[i];
}

inline void TriRepGenerator::PointGroup::Init()
{
	InitChainHead(&mLeftChain);
	InitChainHead(&mRightChain);
}

inline void TriRepGenerator::PointGroup::AddChainPoint(PointGroup::Point* inChainHead, int inX, int inY, Point::EPointType inType)
{
	PointGroup::Point* p = new PointGroup::Point;
	p->x = inX;
	p->y = inY;
	p->mType = inType;
	p->mChainNext = inChainHead;
	p->mChainPrev = inChainHead->mChainPrev;
	p->mChainNext->mChainPrev = p->mChainPrev->mChainNext = p;
	p->mChainHead = inChainHead;
	mPoints.push_back(p);
}

inline void TriRepGenerator::PointGroup::AddLeftChainPoint(int inX, int inY, Point::EPointType inType)
{
	AddChainPoint(&mLeftChain, inX, inY, inType);
}

inline void TriRepGenerator::PointGroup::AddRightChainPoint(int inX, int inY, Point::EPointType inType)
{
	AddChainPoint(&mRightChain, inX, inY, inType);
}

inline void TriRepGenerator::PointGroup::RemoveRedundantPoints()
{
	int aRemovedCount;
	do
	{
		aRemovedCount = 0;
		PointGroup::Point* aChains[2] = { &mLeftChain, &mRightChain };
		for (int iChain = 0; iChain < 2; ++iChain)
		{
			PointGroup::Point* aChainHead = aChains[iChain];
			PointGroup::Point* next;
			for (PointGroup::Point* p = aChainHead->mChainNext; p != aChainHead; p = next)
			{
				next = p->mChainNext;
				if (p->mType == Point::PT_Default && p->mChainPrev->mType != Point::PT_ChainHead && p->mChainNext->mType != Point::PT_ChainHead)
				{
					int nextDeltaX = p->mChainNext->x - p->x;
					int nextDeltaY = p->mChainNext->y - p->y;
					int prevDeltaX = p->x - p->mChainPrev->x;
					int prevDeltaY = p->y - p->mChainPrev->y;
					bool canRemove = false;
					if (nextDeltaX == 0)
					{
						if (prevDeltaX == 0)
							canRemove = true;
					}
					else if (prevDeltaX != 0)
					{
						float nextSlope = (float)nextDeltaY / nextDeltaX;
						float prevSlope = (float)prevDeltaY / prevDeltaX;
						if (fabsf(nextSlope - prevSlope) < 0.000001f)
							canRemove = true;
					}
					if (canRemove)
					{
						p->mChainNext->mChainPrev = p->mChainPrev;
						p->mChainPrev->mChainNext = p->mChainNext;
						p->mChainNext = p->mChainPrev = p;
						p->mType = Point::PT_Removed;
						++aRemovedCount;
					}
				}
			}
		}
		for (int iChain = 0; iChain < 2; ++iChain)
		{
			PointGroup::Point* aChainHead = aChains[iChain];
			PointGroup::Point* next;
			for (PointGroup::Point* p = aChainHead->mChainNext; p != aChainHead; p = next)
			{
				next = p->mChainNext;
				if (p->mType == Point::PT_Default && next->mType == Point::PT_Default && next->mChainNext->mType == Point::PT_Default)
				{
					int firstDeltaX = next->x - p->x;
					int firstDeltaY = next->y - p->y;
					int secondDeltaX = next->mChainNext->x - next->x;
					int secondDeltaY = next->mChainNext->y - next->y;
					if (iChain == 0)
					{
						if (firstDeltaX > 0 && firstDeltaY == firstDeltaX && secondDeltaX == 0 && secondDeltaY <= 4)
							next->mType = Point::PT_PendingRemove;
						else if (secondDeltaX < 0 && secondDeltaY == -secondDeltaX && firstDeltaX == 0 && firstDeltaY <= 4)
							next->mType = Point::PT_PendingRemove;
					}
					else
					{
						if (firstDeltaX < 0 && firstDeltaY == -firstDeltaX && secondDeltaX == 0 && secondDeltaY <= 4)
							next->mType = Point::PT_PendingRemove;
						else if (secondDeltaX > 0 && secondDeltaY == secondDeltaX && firstDeltaX == 0 && firstDeltaY <= 4)
							next->mType = Point::PT_PendingRemove;
					}
				}
			}
			for (PointGroup::Point* p = aChainHead->mChainNext; p != aChainHead; p = next)
			{
				next = p->mChainNext;
				if (p->mType == Point::PT_PendingRemove)
				{
					p->mChainNext->mChainPrev = p->mChainPrev;
					p->mChainPrev->mChainNext = p->mChainNext;
					p->mChainNext = p->mChainPrev = p;
					p->mType = Point::PT_Removed;
					++aRemovedCount;
				}
			}
		}
	} while (aRemovedCount != 0);
}

inline TriRepGenerator::SpanSet::SpanSet()
{
	mGroupCount = 0;
}

inline TriRepGenerator::SpanSet::~SpanSet()
{
}

inline void TriRepGenerator::SpanSet::InitFromCoverageGrid(TriRepGenerator::CoverageGrid* inGrid)
{
	if (inGrid == NULL)
		return;

	uchar* aGridBits = inGrid->mGrid;
	int aGridWidth = inGrid->mGridWidth;
	int aGridHeight = inGrid->mGridHeight;
	mRows.resize(aGridHeight);
	for (int y = 0; y < aGridHeight; ++y)
	{
		uchar* gridSpan = &aGridBits[aGridWidth * y];
		SpanRow* row = &mRows[y];
		int spanStart = -1;
		int spanEnd = -1;
		for (int x = 0; x < aGridWidth + 1; x++)
		{
			if (x < aGridWidth && gridSpan[x])
			{
				if (spanStart < 0)
					spanStart = x;
				spanEnd = x;
			}
			else if (spanStart >= 0)
			{
				SpanRow::Span s;
				s.mStartX = spanStart;
				s.mEndX = spanEnd;
				s.mEndY = y;
				s.mStartY = y;
				row->mSpans.push_back(s);
				spanStart = -1;
				spanEnd = -1;
			}
		}
	}
}

inline void TriRepGenerator::SpanSet::GroupMonotoneSpans()
{
	int aRowCount = mRows.size();
	int aCurGroup = 0;
	if (aRowCount > 0)
	{
		int aSpanCount = mRows[0].mSpans.size();
		for (int iSpan = 0; iSpan < aSpanCount; ++iSpan)
			mRows[0].mSpans[iSpan].mGroup = aCurGroup++;
	}
	for (int iRow = 1; iRow < aRowCount; ++iRow)
	{
		SpanRow* aPrevRow = &mRows[iRow - 1];
		SpanRow* aCurRow = &mRows[iRow];
		int aPrevSpanCount = aPrevRow->mSpans.size();
		int aCurSpanCount = aCurRow->mSpans.size();
		for (int iCurSpan = 0; iCurSpan < aCurSpanCount; ++iCurSpan)
		{
			SpanRow::Span* r = &aCurRow->mSpans[iCurSpan];
			for (int iPrevSpan = 0; iPrevSpan < aPrevSpanCount; ++iPrevSpan)
			{
				SpanRow::Span* p = &aPrevRow->mSpans[iPrevSpan];
				if (p->mMonotoneOpen && r->mEndX >= p->mStartX && r->mStartX <= p->mEndX)
				{
					r->mGroup = p->mGroup;
					p->mMonotoneOpen = false;
					break;
				}
			}
			if (r->mGroup < 0)
				r->mGroup = aCurGroup++;
		}
	}
	mGroupCount = aCurGroup;
}

inline bool TriRepGenerator::SpanSet::IsRangeOpen(int inStartX, int inEndX, int inY)
{
	SpanRow* aRow = &mRows[inY];
	int aSpanCount = aRow->mSpans.size();
	for (int iSpan = 0; iSpan < aSpanCount; iSpan++)
	{
		SpanRow::Span* s = &aRow->mSpans[iSpan];
		if (s->mEndX >= inStartX && s->mStartX <= inEndX)
			return false;
	}
	return true;
}


inline void TriRepGenerator::SpanSet::GeneratePointGroups(std::vector<PointGroup>& outPointGroups)
{
	std::vector<PointGroup::BarGroup> aBarGroups;
	aBarGroups.resize(mGroupCount);
	int aRowCount = mRows.size();
	for (int iRow = 0; iRow < aRowCount; iRow++)
	{
		SpanRow* aRow = &mRows[iRow];
		int aSpanCount = aRow->mSpans.size();
		for (int iSpan = 0; iSpan < aSpanCount; ++iSpan)
		{
			SpanRow::Span* r = &aRow->mSpans[iSpan];
			PointGroup::BarGroup* bg = &aBarGroups[r->mGroup];
			if (bg->mLastSpan)
				bg->mBars.push_back(PointGroup::BarGroup::Bar(std::min(r->mStartX, bg->mLastSpan->mStartX), std::max(r->mEndX, bg->mLastSpan->mEndX), r->mStartY));
			else
				bg->mBars.push_back(PointGroup::BarGroup::Bar(r->mStartX, r->mEndX, r->mStartY));
			bg->mLastSpan = r;
		}
	}

	outPointGroups.resize(mGroupCount);
	for (int iGroup = 0; iGroup < mGroupCount; ++iGroup)
	{
		PointGroup::BarGroup* bg = &aBarGroups[iGroup];
		PointGroup* pg = &outPointGroups[iGroup];
		pg->Init();
		if (bg->mLastSpan)
			bg->mBars.push_back(PointGroup::BarGroup::Bar(bg->mLastSpan->mStartX, bg->mLastSpan->mEndX, bg->mLastSpan->mStartY + 1));

		int aBarCount = bg->mBars.size();
		if (aBarCount == 0)
			continue;

		pg->AddLeftChainPoint(bg->mBars[0].mStartX, bg->mBars[0].mY, PointGroup::Point::PT_Default);
		pg->AddRightChainPoint(bg->mBars[0].mEndX + 1, bg->mBars[0].mY, PointGroup::Point::PT_Default);
		for (int iBar = 1; iBar < aBarCount; iBar++)
		{
			PointGroup::BarGroup::Bar* p = &bg->mBars[iBar - 1];
			PointGroup::BarGroup::Bar* b = &bg->mBars[iBar];
			if (b->mStartX < p->mStartX && !IsRangeOpen(b->mStartX, p->mStartX - 1, p->mY))
				pg->AddLeftChainPoint(p->mStartX, b->mY, PointGroup::Point::PT_EarStart);
			else if (b->mStartX > p->mStartX && !IsRangeOpen(p->mStartX, b->mStartX - 1, p->mY))
				pg->AddLeftChainPoint(b->mStartX, p->mY, PointGroup::Point::PT_EarEnd);
			pg->AddLeftChainPoint(b->mStartX, b->mY, PointGroup::Point::PT_Default);

			if (b->mEndX > p->mEndX && !IsRangeOpen(p->mEndX + 1, b->mEndX, p->mY))
				pg->AddRightChainPoint(p->mEndX + 1, b->mY, PointGroup::Point::PT_EarStart);
			else if (b->mEndX < p->mEndX && !IsRangeOpen(b->mEndX + 1, p->mEndX, p->mY))
				pg->AddRightChainPoint(b->mEndX + 1, p->mY, PointGroup::Point::PT_EarEnd);
			pg->AddRightChainPoint(b->mEndX + 1, b->mY, PointGroup::Point::PT_Default);
		}
		pg->RemoveRedundantPoints();
	}
}

inline int TriRepGenerator::SpanSet::GetWinding(int p0x, int p0y, int p1x, int p1y, int p2x, int p2y)
{
	return (p1x - p0x) * (p2y - p0y) - (p1y - p0y) * (p2x - p0x);
}

inline void TriRepGenerator::SpanSet::AddTri(std::vector<Sexy::MemoryImage::TriRep::Tri>& outTris, PointGroup::Point** inTri, int inWidth, int inHeight, int inGroup)
{
	PointGroup::Point* tri[3] = { inTri[0], inTri[1], inTri[2] };
	if (GetWinding(tri[0]->x, tri[0]->y, tri[1]->x, tri[1]->y, tri[2]->x, tri[2]->y) < 0)
		std::swap(tri[1], tri[2]);

	outTris.push_back(Sexy::MemoryImage::TriRep::Tri(tri[0]->x / (float)inWidth, tri[0]->y / (float)inHeight, tri[1]->x / (float)inWidth, tri[1]->y / (float)inHeight, tri[2]->x / (float)inWidth, tri[2]->y / (float)inHeight));
}

inline void TriRepGenerator::SpanSet::TriangulatePointGroups(std::vector<PointGroup>& inPointGroups, std::vector<Sexy::MemoryImage::TriRep::Tri>& outTris)
{
	struct Local
	{
		static int PointCompare(const void* a, const void* b)
		{
			PointGroup::Point* p1 = *(PointGroup::Point**)a;
			PointGroup::Point* p2 = *(PointGroup::Point**)b;
			if (p1->y < p2->y)
				return -1;
			if (p1->y > p2->y)
				return 1;
			if (p1->x <= p2->x)
				return -1;
			return 1;
		}
	};

	int aQuadResDim = mRows.size();
	for (int iPointGroup = 0; iPointGroup < (int)inPointGroups.size(); iPointGroup++)
	{
		PointGroup* pg = &inPointGroups[iPointGroup];
		std::vector<PointGroup::Point*> aSortedPoints;
		PointGroup::Point* aChains[2] = { &pg->mLeftChain, &pg->mRightChain };
		for (int iChain = 0; iChain < 2; iChain++)
		{
			PointGroup::Point* aChainHead = aChains[iChain];
			for (PointGroup::Point* p = aChainHead->mChainNext; p != aChainHead; p = p->mChainNext)
			{
				PointGroup::Point* tri[3] = { NULL, NULL, NULL };
				if (p->mType == PointGroup::Point::PT_EarStart)
				{
					tri[0] = p;
					tri[1] = p->mChainNext;
					tri[2] = tri[1]->mChainNext;
				}
				else if (p->mType == PointGroup::Point::PT_EarEnd)
				{
					tri[0] = p->mChainPrev->mChainPrev;
					tri[1] = p->mChainPrev;
					tri[2] = p;
				}
				if (tri[0])
				{
					AddTri(outTris, tri, aQuadResDim, aQuadResDim, 0);
					PointGroup::Point* r = tri[1];
					r->mChainNext->mChainPrev = r->mChainPrev;
					r->mChainPrev->mChainNext = r->mChainNext;
					r->mChainNext = r;
					r->mChainPrev = r;
					r->mType = PointGroup::Point::PT_Removed;
					p->mType = PointGroup::Point::PT_Default;
				}
			}
			for (PointGroup::Point* p = aChainHead->mChainNext; p != aChainHead; p = p->mChainNext)
				aSortedPoints.push_back(p);
		}

		if (aSortedPoints.size() < 3)
			continue;

		qsort(&aSortedPoints[0], aSortedPoints.size(), sizeof(PointGroup::Point*), Local::PointCompare);

		std::vector<PointGroup::Point*> aPointStack;
		int aPointCount = aSortedPoints.size();
		aPointStack.push_back(aSortedPoints[0]);
		aPointStack.push_back(aSortedPoints[1]);
		for (int iPoint = 2; iPoint < aPointCount; iPoint++)
		{
			PointGroup::Point* u = aSortedPoints[iPoint];
			PointGroup::Point* vBottom = aPointStack.front();
			PointGroup::Point* vTop = aPointStack.back();
			bool adjBottom = u->mChainNext == vBottom || u->mChainPrev == vBottom;
			bool adjTop = u->mChainNext == vTop || u->mChainPrev == vTop;
			if (adjBottom && !adjTop)
			{
				int aStackSize = aPointStack.size();
				for (int iStackPoint = 1; iStackPoint < aStackSize; iStackPoint++)
				{
					PointGroup::Point* tri[3];
					tri[0] = aPointStack[iStackPoint - 1];
					tri[1] = aPointStack[iStackPoint];
					tri[2] = u;
					AddTri(outTris, tri, aQuadResDim, aQuadResDim, 1);
				}
				aPointStack.clear();
				aPointStack.push_back(vTop);
				aPointStack.push_back(u);
			}
			else if (adjTop && !adjBottom)
			{
				while (aPointStack.size() > 1)
				{
					PointGroup::Point* tri[3];
					tri[0] = *(&aPointStack.back() - 1);
					tri[1] = aPointStack.back();
					tri[2] = u;
					if (u->mChainHead == &pg->mLeftChain)
					{
						if (GetWinding(tri[0]->x, tri[0]->y, tri[1]->x, tri[1]->y, tri[2]->x, tri[2]->y) > 0)
							break;
					}
					else
					{
						if (GetWinding(tri[0]->x, tri[0]->y, tri[1]->x, tri[1]->y, tri[2]->x, tri[2]->y) < 0)
							break;
					}
					AddTri(outTris, tri, aQuadResDim, aQuadResDim, 2);
					aPointStack.pop_back();
				}
				aPointStack.push_back(u);
			}
		}
	}
}

inline void TriRepGenerator::SpanSet::ConvertToTris(std::vector<Sexy::MemoryImage::TriRep::Tri>& outTris)
{
	std::vector<PointGroup> aPointGroups;
	GeneratePointGroups(aPointGroups);
	TriangulatePointGroups(aPointGroups, outTris);
}

inline TriRepGenerator::TriRepGenerator()
{
}

inline bool TriRepGenerator::GenerateLevel(Sexy::MemoryImage::TriRep::Level* inLevel, Sexy::MemoryImage* inImage, int inGridWidth, int inGridHeight, bool inAdditive)
{
	if (inLevel == NULL)
		return false;

	inLevel->mDetailX = inGridWidth;
	inLevel->mDetailY = inGridHeight;
	inLevel->mRegionWidth = inImage->mNumCols;
	inLevel->mRegionHeight = inImage->mNumRows;
	inLevel->mRegions.reserve(inLevel->mRegionWidth * inLevel->mRegionHeight);
	for (int ry = 0; ry < inLevel->mRegionHeight; ++ry)
	{
		for (int rx = 0; rx < inLevel->mRegionWidth; ++rx)
		{
			Sexy::Rect aSrcRect;
			aSrcRect.mWidth = inImage->mWidth / inLevel->mRegionWidth;
			aSrcRect.mHeight = inImage->mHeight / inLevel->mRegionHeight;
			aSrcRect.mX = aSrcRect.mWidth * rx;
			aSrcRect.mY = aSrcRect.mHeight * ry;
			inLevel->mRegions.push_back(Sexy::MemoryImage::TriRep::Level::Region());
			Sexy::MemoryImage::TriRep::Level::Region* aRegion = &inLevel->mRegions.back();
			aRegion->mRect = aSrcRect;
			CoverageGrid aCoverageGrid;
			aCoverageGrid.InitFromImage(inImage, &aSrcRect, inGridWidth, inGridHeight, inAdditive, 85.0f);
			if (aCoverageGrid.mGrid)
			{
				SpanSet aRegSpanSet;
				aRegSpanSet.InitFromCoverageGrid(&aCoverageGrid);
				aRegSpanSet.GroupMonotoneSpans();
				aRegSpanSet.ConvertToTris(aRegion->mTris);
				if (!aRegion->mTris.empty())
				{
					float uScale = (float)aSrcRect.mWidth / inImage->mWidth;
					float vScale = (float)aSrcRect.mHeight / inImage->mHeight;
					float uOffset = (float)aSrcRect.mX / inImage->mWidth;
					float vOffset = (float)aSrcRect.mY / inImage->mHeight;
					int aTriCount = aRegion->mTris.size();
					Sexy::MemoryImage::TriRep::Tri* aTri = &aRegion->mTris.front();
					for (int iTri = 0; iTri < aTriCount; ++iTri, ++aTri)
					{
						for (int j = 0; j < 3; ++j)
						{
							aTri->p[j].u = aTri->p[j].u * uScale + uOffset;
							aTri->p[j].v = aTri->p[j].v * vScale + vOffset;
						}
					}
				}
			}
		}
	}
	return !inLevel->mRegions.empty();
}

bool MemoryImage::BuildTriRep(TriRep* inTriRep, bool inAdditive, bool inForceRebuild)
{
	if (!inTriRep->mLevels.empty() && !inForceRebuild)
		return true;
	if (HasImageFlag(ImageFlag_NoTriRep | ImageFlag_RenderTarget))
		return true;

	inTriRep->mLevels.clear();
	if (mWidth < 32 || mHeight < 32)
		return true;

	GetBits();
	if (mBits == NULL)
		return false;

	TriRepGenerator trg;
	inTriRep->mLevels.push_back(TriRep::Level());
	TriRep::Level* level = &inTriRep->mLevels.back();
	if (!trg.GenerateLevel(level, this, 16, 16, inAdditive))
		inTriRep->mLevels.pop_back();
	return true;
}

/////////////// Drawing ///////////////

void MemoryImage::NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	uint32* aBits = GetBits();
	uint32 color = theColor.ToInt();

	int aX0 = (int)theStartX, aX1 = (int)theEndX;
	int aY0 = (int)theStartY, aY1 = (int)theEndY;
	int aXinc = 1;
	if (aY0 > aY1)
	{
		int aTempX = aX0, aTempY = aY0;
		aX0 = aX1; aY0 = aY1;
		aX1 = aTempX; aY1 = aTempY;
		double aTempXd = theStartX, aTempYd = theStartY;
		theStartX = theEndX; theStartY = theEndY;
		theEndX = aTempXd; theEndY = aTempYd;
	}

	int dx = aX1 - aX0;
	int dy = aY1 - aY0;
	double dxd = theEndX - theStartX;
	double dyd = theEndY - theStartY;
	if (dx < 0)
	{
		dx = -dx;
		aXinc = -1;
		dxd = -dxd;
	}

	if (theColor.mAlpha != 255)
	{
		const int STRIDE = mWidth;
		uint32* aDestPixels = &aBits[aY0*STRIDE + aX0];
		ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
		if (dx >= dy)
		{
			uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
			int oma = 256 - a;
			uint32 dest = *aDestPixels;
			if (a != 0)
			{
				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
				a = 255 * a / aNewDestAlpha;
				oma = 256 - a;
				*aDestPixels = (aNewDestAlpha << 24) |
						((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
						((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
						((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
			}
			while (--dx)
			{
				anErrAcc += anErrAdj;
				if (anErrAcc >= 0x10000)
				{
					anErrAcc &= 0xFFFF;
					aDestPixels += STRIDE;
					aY0++;
				}
				aDestPixels += aXinc;

				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				dest = *aDestPixels;
				a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
				oma = 256 - a;

				if (a != 0)
				{
					int aDestAlpha = dest >> 24;
					int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
					a = 255 * a / aNewDestAlpha;
					oma = 256 - a;
					*aDestPixels = (aNewDestAlpha << 24) |
							((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
							((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
				}
				if (aY0 < mHeight-1)
				{
					dest = *(aDestPixels+STRIDE);
					a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
					oma = 256 - a;
					if (a != 0)
					{
						int aDestAlpha = dest >> 24;
						int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
						a = 255 * a / aNewDestAlpha;
						oma = 256 - a;
						*(aDestPixels+STRIDE) = (aNewDestAlpha << 24) |
								((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
								((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
					}
				}
			}
		}
		else
		{
			uint32 anErrAdj = (uint32)(dxd / dyd * 0x10000);

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
			int oma = 256 - a;
			uint32 dest = *aDestPixels;
			if (a != 0)
			{
				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
				a = 255 * a / aNewDestAlpha;
				oma = 256 - a;
				*aDestPixels = (aNewDestAlpha << 24) |
						((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
						((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
						((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
			}
			while (--dy)
			{
				anErrAcc += anErrAdj;
				if (anErrAcc >= 0x10000)
				{
					anErrAcc &= 0xFFFF;
					aDestPixels += aXinc;
					aX0 += aXinc;
				}
				aDestPixels += STRIDE;

				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				dest = *aDestPixels;
				int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
				int oma = 256 - a;

				if (a != 0)
				{
					int aDestAlpha = dest >> 24;
					int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
					a = 255 * a / aNewDestAlpha;
					oma = 256 - a;
					*aDestPixels = (aNewDestAlpha << 24) |
							((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
							((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
				}
				if (aX0 < STRIDE-1)
				{
					a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
					oma = 256 - a;
					if (a != 0)
					{
						dest = *(aDestPixels+aXinc);
						int aDestAlpha = dest >> 24;
						int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
						a = 255 * a / aNewDestAlpha;
						oma = 256 - a;
						*(aDestPixels+aXinc) = (aNewDestAlpha << 24) |
								((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
								((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
					}
				}
			}
		}
		aDestPixels = &aBits[aY1*STRIDE + aX1];
		uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
		uchar aWeight2 = (aWeight ^ 0xFF);

		int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
		int oma = 256 - a;
		uint32 dest = *aDestPixels;
		if (a != 0)
		{
			int aDestAlpha = dest >> 24;
			int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
			a = 255 * a / aNewDestAlpha;
			oma = 256 - a;
			*aDestPixels = (aNewDestAlpha << 24) |
					((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
					((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
					((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
		}
	}
	else
	{
		const int STRIDE = mWidth;
		uint32* aDestPixels = &aBits[aY0*STRIDE + aX0];
		ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
		if (dx >= dy)
		{
			uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			int a = aWeight;
			int oma = 256 - a;
			uint32 dest = *aDestPixels;
			if (a != 0)
			{
				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
				a = 255 * a / aNewDestAlpha;
				oma = 256 - a;
				*aDestPixels = (aNewDestAlpha << 24) |
						((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
						((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
						((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
			}
			while (--dx)
			{
				anErrAcc += anErrAdj;
				if (anErrAcc >= 0x10000)
				{
					anErrAcc &= 0xFFFF;
					aDestPixels += STRIDE;
					aY0++;
				}
				aDestPixels += aXinc;

				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				dest = *aDestPixels;
				a = aWeight;
				oma = 256 - a;

				if (a != 0)
				{
					int aDestAlpha = dest >> 24;
					int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
					a = 255 * a / aNewDestAlpha;
					oma = 256 - a;
					*aDestPixels = (aNewDestAlpha << 24) |
							((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
							((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
				}
				if (aY0 < mHeight-1)
				{
					dest = *(aDestPixels+STRIDE);
					a = aWeight2;
					oma = 256 - a;
					if (a != 0)
					{
						int aDestAlpha = dest >> 24;
						int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
						a = 255 * a / aNewDestAlpha;
						oma = 256 - a;
						*(aDestPixels+STRIDE) = (aNewDestAlpha << 24) |
								((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
								((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
					}
				}
			}
		}
		else
		{
			uint32 anErrAdj = (uint32)(dxd / dyd * 0x10000);

			uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
			uchar aWeight2 = (aWeight ^ 0xFF);

			int a = aWeight;
			int oma = 256 - a;
			uint32 dest = *aDestPixels;
			if (a != 0)
			{
				int aDestAlpha = dest >> 24;
				int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
				a = 255 * a / aNewDestAlpha;
				oma = 256 - a;
				*aDestPixels = (aNewDestAlpha << 24) |
						((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
						((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
						((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
			}
			while (--dy)
			{
				anErrAcc += anErrAdj;
				if (anErrAcc >= 0x10000)
				{
					anErrAcc &= 0xFFFF;
					aDestPixels += aXinc;
					aX0 += aXinc;
				}
				aDestPixels += STRIDE;

				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				dest = *aDestPixels;
				int a = aWeight;
				int oma = 256 - a;

				if (a != 0)
				{
					int aDestAlpha = dest >> 24;
					int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
					a = 255 * a / aNewDestAlpha;
					oma = 256 - a;
					*aDestPixels = (aNewDestAlpha << 24) |
							((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
							((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
				}
				if (aX0 < STRIDE-1)
				{
					a = aWeight2;
					oma = 256 - a;
					if (a != 0)
					{
						dest = *(aDestPixels+aXinc);
						int aDestAlpha = dest >> 24;
						int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
						a = 255 * a / aNewDestAlpha;
						oma = 256 - a;
						*(aDestPixels+aXinc) = (aNewDestAlpha << 24) |
								((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
								((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
					}
				}
			}
		}
		aDestPixels = &aBits[aY1*STRIDE + aX1];
		uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
		uchar aWeight2 = (aWeight ^ 0xFF);

		int a = aWeight;
		int oma = 256 - a;
		uint32 dest = *aDestPixels;
		if (a != 0)
		{
			int aDestAlpha = dest >> 24;
			int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
			a = 255 * a / aNewDestAlpha;
			oma = 256 - a;
			*aDestPixels = (aNewDestAlpha << 24) |
					((((color & 0xFF0000) * a + (dest & 0xFF0000) * oma) >> 8) & 0xFF0000) |
					((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00) |
					((((color & 0x0000FF) * a + (dest & 0x0000FF) * oma) >> 8) & 0x0000FF);
		}
	}

	BitsChanged();
}

void MemoryImage::AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
}

void MemoryImage::AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	double aMinX = std::min(theStartX, theEndX);
	double aMinY = std::min(theStartY, theEndY);
	double aMaxX = std::max(theStartX, theEndX);
	double aMaxY = std::max(theStartY, theEndY);

	uint32 aRMask = 0xFF0000;
	uint32 aGMask = 0x00FF00;
	uint32 aBMask = 0x0000FF;
	int aRedShift = 16;
	int aGreenShift = 8;
	int aBlueShift = 0;

	uchar* aMaxTable = mApp->mAdd8BitMaxTable;
	uint32* aSurface = GetBits();

	uint32 rc = ((theColor.mRed * theColor.mAlpha) / 255);
	uint32 gc = ((theColor.mGreen * theColor.mAlpha) / 255);
	uint32 bc = ((theColor.mBlue * theColor.mAlpha) / 255);

	double dv = theEndY - theStartY;
	double dh = theEndX - theStartX;
	int G, DeltaG1, DeltaG2;
	double swap;
	int inc = 1;
	int aCurX;
	int aCurY;
	int aRowWidth = mWidth;
	int aRowAdd = aRowWidth;

	if (abs(dv) < abs(dh))
	{
		// Mostly horizontal
		if (dh < 0)
		{
			dh = -dh;
			dv = -dv;
			swap = theEndY;
			theEndY = theStartY;
			theStartY = swap;
			swap = theEndX;
			theEndX = theStartX;
			theStartX = swap;
		}

		if (dv < 0)
		{
			dv = -dv;
			inc = -1;
			aRowAdd = -aRowAdd;
		}

		uint32* aDestPixels = aSurface + ((int) theStartY * aRowWidth) + (int) theStartX;
		uint32 dest = *aDestPixels;

		int r = aMaxTable[((dest & aRMask) >> aRedShift) + rc];
		int g = aMaxTable[((dest & aGMask) >> aGreenShift) + gc];
		int b = aMaxTable[((dest & aBMask) >> aBlueShift) + bc];

		*(aDestPixels++) =
			0xFF000000 |
			(r << aRedShift) |
			(g << aGreenShift) |
			(b << aBlueShift);

		aCurY = theStartY;
		aCurX = theStartX + 1;

		G = 2 * dv - dh;
		DeltaG1 = 2 * (dv - dh);
		DeltaG2 = 2 * dv;

		while (aCurX <= theEndX)
		{
			if (G > 0)
			{
				G += DeltaG1;
				aCurY += inc;
				aDestPixels += aRowAdd;

				if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
					break;
			}
			else
				G += DeltaG2;

			dest = *aDestPixels;

			r = aMaxTable[((dest & aRMask) >> aRedShift) + rc];
			g = aMaxTable[((dest & aGMask) >> aGreenShift) + gc];
			b = aMaxTable[((dest & aBMask) >> aBlueShift) + bc];

			*(aDestPixels++) =
				0xFF000000 |
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aCurX++;
		}
	}
	else
	{
		// Mostly vertical
		if ( dv < 0 )
		{
			dh = -dh;
			dv = -dv;
			swap = theEndY;
			theEndY = theStartY;
			theStartY = swap;
			swap = theEndX;
			theEndX = theStartX;
			theStartX = swap;
		}

		if (dh < 0)
		{
			dh = -dh;
			inc = -1;
		}

		uint32* aDestPixels = aSurface + ((int) theStartY * mWidth) + (int) theStartX;

		uint32 dest = *aDestPixels;

		int r = aMaxTable[((dest & aRMask) >> aRedShift) + rc];
		int g = aMaxTable[((dest & aGMask) >> aGreenShift) + gc];
		int b = aMaxTable[((dest & aBMask) >> aBlueShift) + bc];

		*aDestPixels =
			0xFF000000 |
			(r << aRedShift) |
			(g << aGreenShift) |
			(b << aBlueShift);

		aDestPixels += aRowAdd;

		aCurX = theStartX;
		aCurY = theStartY + 1;

		G = 2 * dh - dv;
		DeltaG1 = 2 * ( dh - dv );
		DeltaG2 = 2 * dh;
		while (aCurY <= theEndY)
		{
			if ( G > 0 )
			{
				G += DeltaG1;
				aCurX += inc;
				aDestPixels += inc;

				if (aCurX<aMinX || aCurY<aMinY || aCurX>aMaxX || aCurY>aMaxY)
					break;
			}
			else
				G += DeltaG2;

			dest = *aDestPixels;

			r = aMaxTable[((dest & aRMask) >> aRedShift) + rc];
			g = aMaxTable[((dest & aGMask) >> aGreenShift) + gc];
			b = aMaxTable[((dest & aBMask) >> aBlueShift) + bc];

			*aDestPixels =
				0xFF000000 |
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aCurY++;
			aDestPixels += aRowAdd;
		}
	}
}


void MemoryImage::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode, bool antiAlias)
{
	if (theStartY == theEndY)
	{
		int aStartX = std::min(theStartX, theEndX);
		int aEndX = std::max(theStartX, theEndX);

		FillRect(Rect(aStartX, theStartY, aEndX-aStartX+1, 1), theColor, theDrawMode);
		return;
	}
	else if (theStartX == theEndX)
	{
		int aStartY = std::min(theStartY, theEndY);
		int aEndY = std::max(theStartY, theEndY);

		FillRect(Rect(theStartX, aStartY, 1, aEndY-aStartY+1), theColor, theDrawMode);
		return;
	}

	if (antiAlias)
	{
		switch (theDrawMode)
		{
		case Graphics::DRAWMODE_NORMAL:
			NormalDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor);
			break;
		case Graphics::DRAWMODE_ADDITIVE:
			AdditiveDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor);
			break;
		}
	}
	else
	{
		switch (theDrawMode)
		{
		case Graphics::DRAWMODE_NORMAL:
			NormalDrawLine(theStartX, theStartY, theEndX, theEndY, theColor);
			break;
		case Graphics::DRAWMODE_ADDITIVE:
			AdditiveDrawLine(theStartX, theStartY, theEndX, theEndY, theColor);
			break;
		}
	}

	BitsChanged();
}

void MemoryImage::Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	switch (theDrawMode)
	{
	case Graphics::DRAWMODE_NORMAL:
		NormalBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	case Graphics::DRAWMODE_ADDITIVE:
		AdditiveBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	}
}

void MemoryImage::NormalBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
	theImage->mDrawn = true;

	MemoryImage* aSrcMemoryImage = theImage->AsMemoryImage();

	if (aSrcMemoryImage != NULL)
	{
		if (aSrcMemoryImage->mColorTable == NULL)
		{
			uint32* aSrcPixelsRow = aSrcMemoryImage->GetBits() + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

			{
				uint32* aDestPixelsRow = GetBits() + (theY * mWidth) + theX;

				if ((mHasAlpha) || (mHasTrans) || (theColor != Color::White))
				{
					if (theColor == Color::White)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uint32* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (*(aSrcPtr++));
								ulong dest = *aDestPixels;

								int a = src >> 24;

								if (a != 0)
								{
									int aDestAlpha = dest >> 24;
									int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
									a = 255 * a / aNewDestAlpha;

									int oma = 256 - a;

									// TODO: To avoid rounding problems for fully opaque pixels use (a+1) instead of a in the code below since we are dividing by 256
									*(aDestPixels++) = (aNewDestAlpha << 24) |
			#ifdef OPTIMIZE_SOFTWARE_DRAWING
										((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
										((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);
			#else
										((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
										((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
										((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);
			#endif
								}
								else
									aDestPixels++;
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = theColor.mRed;
						int cg = theColor.mGreen;
						int cb = theColor.mBlue;

			#ifdef OPTIMIZE_SOFTWARE_DRAWING
						bool performNormalBlit = true;
						if (cr == cg && cg == cb)
						{
							performNormalBlit = false;
							for (int y = 0; y < theSrcRect.mHeight; y++)
							{
								uint32* aDestPixels = aDestPixelsRow;

								uint32* aSrcPtr = aSrcPixelsRow;

								for (int x = 0; x < theSrcRect.mWidth; x++)
								{
									ulong src = (*(aSrcPtr++));
									ulong dest = *aDestPixels;

									int a = ((src >> 24) * ca) / 255;

									if (a != 0)
									{
										int aDestAlpha = dest >> 24;
										int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

										a = 255 * a / aNewDestAlpha;

										int oma = 256 - a;

										*(aDestPixels++) = (aNewDestAlpha << 24) |
											((((dest & 0xFF00FF) * oma >> 8) + ((((src & 0xFF00FF) * cr >> 8) & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
											((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * cr * a >> 16)) & 0x00FF00);
									}
									else
										aDestPixels++;
								}

								aDestPixelsRow += mWidth;
								aSrcPixelsRow += theImage->mWidth;
							}
						}
						if (performNormalBlit)
			#endif
						{
							for (int y = 0; y < theSrcRect.mHeight; y++)
							{
								uint32* aDestPixels = aDestPixelsRow;

								uint32* aSrcPtr = aSrcPixelsRow;

								for (int x = 0; x < theSrcRect.mWidth; x++)
								{
									ulong src = (*(aSrcPtr++));
									ulong dest = *aDestPixels;

									int a = ((src >> 24) * ca) / 255;

									if (a != 0)
									{
										int aDestAlpha = dest >> 24;
										int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

										a = 255 * a / aNewDestAlpha;

										int oma = 256 - a;

										*(aDestPixels++) = (aNewDestAlpha << 24) |
											((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a * cb) >> 16) & 0x0000FF) |
											((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a * cg) >> 16) & 0x00FF00) |
											((((dest & 0xFF0000) * oma) >> 8) + (((((src & 0xFF0000) * a) >> 8) * cr) >> 8) & 0xFF0000);
									}
									else
										aDestPixels++;
								}

								aDestPixelsRow += mWidth;
								aSrcPixelsRow += theImage->mWidth;
							}
						}
					}
				}
				else
				{
					uchar* aSrcRLAlphaData = aSrcMemoryImage->GetRLAlphaData();
					uchar* aRLAlphaDataRow = aSrcRLAlphaData + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

					for (int y = 0; y < theSrcRect.mHeight; y++)
					{
						uint32* aDestPixels = aDestPixelsRow;

						uint32* aSrcPtr = aSrcPixelsRow;

						uchar* aRLAlphaData = aRLAlphaDataRow;

						for (int aSpanLeft = theSrcRect.mWidth; aSpanLeft > 0; )
						{
							ulong src = (*(aSrcPtr));
							uchar rl = *aRLAlphaData;

							if (rl > aSpanLeft)
								rl = aSpanLeft;

							int oma = 256 - (src >> 24);

							if (oma == 1) // Fully opaque
							{
								for (int i = 0; i < rl; i++)
									*aDestPixels++ = (*(aSrcPtr++));
							}
							else if (oma == 256) // Fully transparent
							{
								aDestPixels += rl;
								aSrcPtr += rl;
							}
							else // Partially transparent
							{
			#ifdef OPTIMIZE_SOFTWARE_DRAWING
								int a = 256 - oma;

								aSrcPtr++;
								ulong dest = *aDestPixels;
								*(aDestPixels++) = (0xFF000000) |
									((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
									((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);

								for (int i = 1; i < rl; i++)
								{
									ulong src = (*(aSrcPtr++));
									int a = (src >> 24);
									int oma = 256 - a;

									ulong dest = *aDestPixels;
									*(aDestPixels++) = (0xFF000000) |
										((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
										((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);
								}
			#else
								int a = 256 - oma;

								aSrcPtr++;
								ulong dest = *aDestPixels;
								*(aDestPixels++) = (0xFF000000) |
									((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
									((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
									((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);

								for (int i = 1; i < rl; i++)
								{
									ulong src = (*(aSrcPtr++));
									int a = (src >> 24);
									int oma = 256 - a;

									ulong dest = *aDestPixels;
									*(aDestPixels++) = (0xFF000000) |
										((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
										((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
										((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);
								}
			#endif
							}

							aRLAlphaData += rl;
							aSpanLeft -= rl;
						}

						aDestPixelsRow += mWidth;
						aSrcPixelsRow += theImage->mWidth;
						aRLAlphaDataRow += theImage->mWidth;
					}
				}
			}

		}
		else
		{
			uint32* aColorTable = aSrcMemoryImage->mColorTable;
			uchar* aSrcPixelsRow = aSrcMemoryImage->mColorIndices + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

			{
				uint32* aDestPixelsRow = GetBits() + (theY * mWidth) + theX;

				if ((mHasAlpha) || (mHasTrans) || (theColor != Color::White))
				{
					if (theColor == Color::White)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uchar* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (aColorTable[*(aSrcPtr++)]);
								ulong dest = *aDestPixels;

								int a = src >> 24;

								if (a != 0)
								{
									int aDestAlpha = dest >> 24;
									int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;
									a = 255 * a / aNewDestAlpha;

									int oma = 256 - a;

									// TODO: To avoid rounding problems for fully opaque pixels use (a+1) instead of a in the code below since we are dividing by 256
									*(aDestPixels++) = (aNewDestAlpha << 24) |
			#ifdef OPTIMIZE_SOFTWARE_DRAWING
										((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
										((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);
			#else
										((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
										((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
										((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);
			#endif
								}
								else
									aDestPixels++;
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = theColor.mRed;
						int cg = theColor.mGreen;
						int cb = theColor.mBlue;

			#ifdef OPTIMIZE_SOFTWARE_DRAWING
						bool performNormalBlit = true;
						if (cr == cg && cg == cb)
						{
							performNormalBlit = false;
							for (int y = 0; y < theSrcRect.mHeight; y++)
							{
								uint32* aDestPixels = aDestPixelsRow;

								uchar* aSrcPtr = aSrcPixelsRow;

								for (int x = 0; x < theSrcRect.mWidth; x++)
								{
									ulong src = (aColorTable[*(aSrcPtr++)]);
									ulong dest = *aDestPixels;

									int a = ((src >> 24) * ca) / 255;

									if (a != 0)
									{
										int aDestAlpha = dest >> 24;
										int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

										a = 255 * a / aNewDestAlpha;

										int oma = 256 - a;

										*(aDestPixels++) = (aNewDestAlpha << 24) |
											((((dest & 0xFF00FF) * oma >> 8) + ((((src & 0xFF00FF) * cr >> 8) & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
											((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * cr * a >> 16)) & 0x00FF00);
									}
									else
										aDestPixels++;
								}

								aDestPixelsRow += mWidth;
								aSrcPixelsRow += theImage->mWidth;
							}
						}
						if (performNormalBlit)
			#endif
						{
							for (int y = 0; y < theSrcRect.mHeight; y++)
							{
								uint32* aDestPixels = aDestPixelsRow;

								uchar* aSrcPtr = aSrcPixelsRow;

								for (int x = 0; x < theSrcRect.mWidth; x++)
								{
									ulong src = (aColorTable[*(aSrcPtr++)]);
									ulong dest = *aDestPixels;

									int a = ((src >> 24) * ca) / 255;

									if (a != 0)
									{
										int aDestAlpha = dest >> 24;
										int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

										a = 255 * a / aNewDestAlpha;

										int oma = 256 - a;

										*(aDestPixels++) = (aNewDestAlpha << 24) |
											((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a * cb) >> 16) & 0x0000FF) |
											((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a * cg) >> 16) & 0x00FF00) |
											((((dest & 0xFF0000) * oma) >> 8) + (((((src & 0xFF0000) * a) >> 8) * cr) >> 8) & 0xFF0000);
									}
									else
										aDestPixels++;
								}

								aDestPixelsRow += mWidth;
								aSrcPixelsRow += theImage->mWidth;
							}
						}
					}
				}
				else
				{
					uchar* aSrcRLAlphaData = aSrcMemoryImage->GetRLAlphaData();
					uchar* aRLAlphaDataRow = aSrcRLAlphaData + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

					for (int y = 0; y < theSrcRect.mHeight; y++)
					{
						uint32* aDestPixels = aDestPixelsRow;

						uchar* aSrcPtr = aSrcPixelsRow;

						uchar* aRLAlphaData = aRLAlphaDataRow;

						for (int aSpanLeft = theSrcRect.mWidth; aSpanLeft > 0; )
						{
							ulong src = (aColorTable[*(aSrcPtr)]);
							uchar rl = *aRLAlphaData;

							if (rl > aSpanLeft)
								rl = aSpanLeft;

							int oma = 256 - (src >> 24);

							if (oma == 1) // Fully opaque
							{
								for (int i = 0; i < rl; i++)
									*aDestPixels++ = (aColorTable[*(aSrcPtr++)]);
							}
							else if (oma == 256) // Fully transparent
							{
								aDestPixels += rl;
								aSrcPtr += rl;
							}
							else // Partially transparent
							{
			#ifdef OPTIMIZE_SOFTWARE_DRAWING
								int a = 256 - oma;

								aSrcPtr++;
								ulong dest = *aDestPixels;
								*(aDestPixels++) = (0xFF000000) |
									((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
									((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);

								for (int i = 1; i < rl; i++)
								{
									ulong src = (aColorTable[*(aSrcPtr++)]);
									int a = (src >> 24);
									int oma = 256 - a;

									ulong dest = *aDestPixels;
									*(aDestPixels++) = (0xFF000000) |
										((((dest & 0xFF00FF) * oma >> 8) + ((src & 0xFF00FF) * a >> 8)) & 0xFF00FF) |
										((((dest & 0x00FF00) * oma >> 8) + ((src & 0x00FF00) * a >> 8)) & 0x00FF00);
								}
			#else
								int a = 256 - oma;

								aSrcPtr++;
								ulong dest = *aDestPixels;
								*(aDestPixels++) = (0xFF000000) |
									((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
									((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
									((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);

								for (int i = 1; i < rl; i++)
								{
									ulong src = (aColorTable[*(aSrcPtr++)]);
									int a = (src >> 24);
									int oma = 256 - a;

									ulong dest = *aDestPixels;
									*(aDestPixels++) = (0xFF000000) |
										((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
										((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
										((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);
								}
			#endif
							}

							aRLAlphaData += rl;
							aSpanLeft -= rl;
						}

						aDestPixelsRow += mWidth;
						aSrcPixelsRow += theImage->mWidth;
						aRLAlphaDataRow += theImage->mWidth;
					}
				}
			}

		}

		BitsChanged();
	}
}

void MemoryImage::AdditiveBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
	theImage->mDrawn = true;

	MemoryImage* aSrcMemoryImage = theImage->AsMemoryImage();

	uchar* aMaxTable = mApp->mAdd8BitMaxTable;

	if (aSrcMemoryImage != NULL)
	{
		if (aSrcMemoryImage->mColorTable == NULL)
		{
			uint32* aSrcBits = aSrcMemoryImage->GetBits();

			{
				uint32* aDestPixelsRow = GetBits() + (theY * mWidth) + theX;
				uint32* aSrcPixelsRow = aSrcBits + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

				if (theColor == Color::White)
				{
					if (aSrcMemoryImage->mHasAlpha)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uint32* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (*(aSrcPtr++));
								ulong dest = *aDestPixels;

								int a = (src&0xFF000000)>>24;
								int r = aMaxTable[((dest & 0xFF0000) + (((src & 0xFF0000)*a)>>8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((src & 0x00FF00)*a)>>8)) >> 8 ];
								int b = aMaxTable[((dest & 0x0000FF) + (((src & 0x0000FF)*a)>>8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uint32* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (*(aSrcPtr++));
								ulong dest = *aDestPixels;

								int r = aMaxTable[((dest & 0xFF0000) + (src & 0xFF0000)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (src & 0x00FF00)) >> 8 ];
								int b = aMaxTable[((dest & 0x0000FF) + (src & 0x0000FF))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
				}
				else
				{
					int ca = theColor.mAlpha;
					int cr = (theColor.mRed * ca) / 255;
					int cg = (theColor.mGreen * ca) / 255;
					int cb = (theColor.mBlue * ca) / 255;

					if (aSrcMemoryImage->mHasAlpha)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uint32* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (*(aSrcPtr++));
								ulong dest = *aDestPixels;

								int a = (src&0xFF000000)>>24;
								int r = aMaxTable[((dest & 0xFF0000) + (((((src & 0xFF0000) * cr) >> 8)*a)>>8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((((src & 0x00FF00) * cg) >> 8)*a)>>8)) >>  8];
								int b = aMaxTable[((dest & 0x0000FF) + (((((src & 0x0000FF) * cb) >> 8)*a)>>8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uint32* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (*(aSrcPtr++));
								ulong dest = *aDestPixels;

								int r = aMaxTable[((dest & 0xFF0000) + (((src & 0xFF0000) * cr) >> 8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((src & 0x00FF00) * cg) >> 8)) >>  8];
								int b = aMaxTable[((dest & 0x0000FF) + (((src & 0x0000FF) * cb) >> 8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
				}
			}

		}
		else
		{
			uint32* aColorTable = aSrcMemoryImage->mColorTable;
			uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

			{
				uint32* aDestPixelsRow = GetBits() + (theY * mWidth) + theX;
				uchar* aSrcPixelsRow = aSrcBits + (theSrcRect.mY * theImage->mWidth) + theSrcRect.mX;

				if (theColor == Color::White)
				{
					if (aSrcMemoryImage->mHasAlpha)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uchar* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (aColorTable[*(aSrcPtr++)]);
								ulong dest = *aDestPixels;

								int a = (src&0xFF000000)>>24;
								int r = aMaxTable[((dest & 0xFF0000) + (((src & 0xFF0000)*a)>>8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((src & 0x00FF00)*a)>>8)) >> 8 ];
								int b = aMaxTable[((dest & 0x0000FF) + (((src & 0x0000FF)*a)>>8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uchar* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (aColorTable[*(aSrcPtr++)]);
								ulong dest = *aDestPixels;

								int r = aMaxTable[((dest & 0xFF0000) + (src & 0xFF0000)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (src & 0x00FF00)) >> 8 ];
								int b = aMaxTable[((dest & 0x0000FF) + (src & 0x0000FF))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
				}
				else
				{
					int ca = theColor.mAlpha;
					int cr = (theColor.mRed * ca) / 255;
					int cg = (theColor.mGreen * ca) / 255;
					int cb = (theColor.mBlue * ca) / 255;

					if (aSrcMemoryImage->mHasAlpha)
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uchar* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (aColorTable[*(aSrcPtr++)]);
								ulong dest = *aDestPixels;

								int a = (src&0xFF000000)>>24;
								int r = aMaxTable[((dest & 0xFF0000) + (((((src & 0xFF0000) * cr) >> 8)*a)>>8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((((src & 0x00FF00) * cg) >> 8)*a)>>8)) >>  8];
								int b = aMaxTable[((dest & 0x0000FF) + (((((src & 0x0000FF) * cb) >> 8)*a)>>8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
					else
					{
						for (int y = 0; y < theSrcRect.mHeight; y++)
						{
							uint32* aDestPixels = aDestPixelsRow;
							uchar* aSrcPtr = aSrcPixelsRow;

							for (int x = 0; x < theSrcRect.mWidth; x++)
							{
								ulong src = (aColorTable[*(aSrcPtr++)]);
								ulong dest = *aDestPixels;

								int r = aMaxTable[((dest & 0xFF0000) + (((src & 0xFF0000) * cr) >> 8)) >> 16];
								int g = aMaxTable[((dest & 0x00FF00) + (((src & 0x00FF00) * cg) >> 8)) >>  8];
								int b = aMaxTable[((dest & 0x0000FF) + (((src & 0x0000FF) * cb) >> 8))      ];

								*(aDestPixels++) = (dest & 0xFF000000) | (r << 16) | (g << 8) | (b);
							}

							aDestPixelsRow += mWidth;
							aSrcPixelsRow += theImage->mWidth;
						}
					}
				}
			}

		}

		BitsChanged();
	}
}

void MemoryImage::BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	BltRotated(theImage,theX,theY,theSrcRect,theClipRect,theColor,theDrawMode,0,0,0);
}

bool MemoryImage::StretchBltClipHelper(const Rect &theSrcRect, const Rect &theClipRect, const Rect &theDestRect, FRect &theSrcRectOut, Rect &theDestRectOut)
{
	theDestRectOut = Rect(theDestRect.mX , theDestRect.mY, theDestRect.mWidth, theDestRect.mHeight).Intersection(theClipRect);

	double aXFactor = theSrcRect.mWidth / (double) theDestRect.mWidth;
	double aYFactor = theSrcRect.mHeight / (double) theDestRect.mHeight;

	theSrcRectOut = FRect((float)((theDestRectOut.mX - theDestRect.mX)*aXFactor) + theSrcRect.mX,
				   (float)((theDestRectOut.mY - theDestRect.mY)*aYFactor) + theSrcRect.mY,
				   (float)((theDestRectOut.mWidth - theDestRect.mWidth)*aXFactor) + theSrcRect.mWidth,
				   (float)((theDestRectOut.mHeight - theDestRect.mHeight)*aYFactor) + theSrcRect.mHeight);

	return theSrcRectOut.mWidth>0 && theSrcRectOut.mHeight>0;
}

bool MemoryImage::StretchBltMirrorClipHelper(const Rect &theSrcRect, const Rect &theClipRect, const Rect &theDestRect, FRect &theSrcRectOut, Rect &theDestRectOut)
{
	theDestRectOut = Rect(theDestRect.mX, theDestRect.mY, theDestRect.mWidth, theDestRect.mHeight).Intersection(theClipRect);

	double aXFactor = theSrcRect.mWidth / (double) theDestRect.mWidth;
	double aYFactor = theSrcRect.mHeight / (double) theDestRect.mHeight;

	int aTotalClip = theDestRect.mWidth - theDestRectOut.mWidth;
	int aLeftClip = theDestRectOut.mX - theDestRect.mX;
	int aRightClip = aTotalClip-aLeftClip;

	theSrcRectOut = FRect((float)((aRightClip)*aXFactor) + theSrcRect.mX,
				   (float)((theDestRectOut.mY - theDestRect.mY)*aYFactor) + theSrcRect.mY,
				   (float)((theDestRectOut.mWidth - theDestRect.mWidth)*aXFactor) + theSrcRect.mWidth,
				   (float)((theDestRectOut.mHeight - theDestRect.mHeight)*aYFactor) + theSrcRect.mHeight);

	return theSrcRectOut.mWidth>0 && theSrcRectOut.mHeight>0;
}

bool MemoryImage::BltRotatedClipHelper(float &theX, float &theY, const Rect &theSrcRect, const Rect &theClipRect, double theRot, FRect &theDestRect, float theRotCenterX, float theRotCenterY)
{
	float aCos = cosf(theRot);
	float aSin = sinf(theRot);

	// Map the four corners and find the bounding rectangle
	float px[4] = { 0, theSrcRect.mWidth, theSrcRect.mWidth, 0 };
	float py[4] = { 0, 0, theSrcRect.mHeight, theSrcRect.mHeight };
	float aMinX = 10000000;
	float aMaxX = -10000000;
	float aMinY = 10000000;
	float aMaxY = -10000000;

	for (int i=0; i<4; i++)
	{
		float ox = px[i] - theRotCenterX;
		float oy = py[i] - theRotCenterY;

		px[i] = (theRotCenterX + ox*aCos + oy*aSin) + theX;
		py[i] = (theRotCenterY + oy*aCos - ox*aSin) + theY;

		if (px[i] < aMinX)
			aMinX = px[i];
		if (px[i] > aMaxX)
			aMaxX = px[i];
		if (py[i] < aMinY)
			aMinY = py[i];
		if (py[i] > aMaxY)
			aMaxY = py[i];
	}

	FRect aClipRect(theClipRect.mX,theClipRect.mY,theClipRect.mWidth,theClipRect.mHeight);

	FRect aDestRect = FRect(aMinX, aMinY, aMaxX-aMinX, aMaxY-aMinY).Intersection(aClipRect);
	if ((aDestRect.mWidth <= 0) || (aDestRect.mHeight <= 0))
		return false;

	theDestRect = aDestRect;
	return true;
}

void MemoryImage::BltRotated(Image* theImage, float theX, float theY, const Rect &theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY)
{
	theImage->mDrawn = true;

	FRect aDestRect;
	if (!BltRotatedClipHelper(theX, theY, theSrcRect, theClipRect, theRot, aDestRect, theRotCenterX, theRotCenterY))
		return;

	MemoryImage* aMemoryImage = theImage ? theImage->AsMemoryImage() : NULL;
	uchar* aMaxTable = mApp->mAdd8BitMaxTable;

	if (aMemoryImage != NULL)
	{
		if (aMemoryImage->mColorTable == NULL)
		{
			uint32* aSrcBits = aMemoryImage->GetBits() + theSrcRect.mX + theSrcRect.mY*theSrcRect.mWidth;

			if (theDrawMode == Graphics::DRAWMODE_NORMAL)
			{
				{
					double aCos = cos(theRot);
					double aSin = sin(theRot);

					int aCosLong = (int) (aCos * 0x10000);
					int aSinLong = (int) (aSin * 0x10000);

					uint32* aDestPixelsRow = GetBits() + ((int)aDestRect.mY * mWidth) + (int)aDestRect.mX;
					int aDestPixelsPitch = mWidth;

					if (theColor == Color::White)
					{

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uint32* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = *(srcptr);
								ulong src2 = *(srcptr+1);
								ulong src3 = *(srcptr+theImage->mWidth);
								ulong src4 = *(srcptr+1+theImage->mWidth);

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = (((((src1&0xFF0000)*a1)) + (((src2&0xFF0000)*a2)) + (((src3&0xFF0000)*a3)) + (((src4&0xFF0000)*a4)))&0xFF000000);
										ulong g = (((((src1&0x00FF00)*a1)) + (((src2&0x00FF00)*a2)) + (((src3&0x00FF00)*a3)) + (((src4&0x00FF00)*a4)))&0x00FF0000);
										ulong b = (((((src1&0x0000FF)*a1)) + (((src2&0x0000FF)*a2)) + (((src3&0x0000FF)*a3)) + (((src4&0x0000FF)*a4)))&0x0000FF00);
										if(a > 250) /* opaque */
											*aDestPixels++ = 0xFF000000 | (r>>8) | (g>>8) | (b>>8);
										else /* blend */
										{
											ulong destPixel = *aDestPixels;
											ulong da = destPixel >> 24;

											ulong dr = (((destPixel&0xFF0000)*da)>>8) & 0xFF0000;
											ulong dg = (((destPixel&0x00FF00)*da)>>8) & 0x00FF00;
											ulong db = (((destPixel&0x0000FF)*da)>>8) & 0x0000FF;

											int finalAlpha = 256 - (((256 - a)*(256 - da))>>8);
											r = ((r + (256-a)*dr)/finalAlpha) & 0xFF0000;
											g = ((g + (256-a)*dg)/finalAlpha) & 0x00FF00;
											b = ((b + (256-a)*db)/finalAlpha) & 0x0000FF;

											*aDestPixels++ = ((finalAlpha-1)<<24) | r | g | b;
										}
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = theColor.mRed + 1;
						int cg = theColor.mGreen + 1;
						int cb = theColor.mBlue + 1;

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uint32* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = *(srcptr);
								ulong src2 = *(srcptr+1);
								ulong src3 = *(srcptr+theImage->mWidth);
								ulong src4 = *(srcptr+1+theImage->mWidth);

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									a1 = (a1*ca)>>8; a2 = (a2*ca)>>8; a3 = (a3*ca)>>8; a4 = (a4*ca)>>8;
									int a = a1+a2+a3+a4;

									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = (cr * (((((src1&0xFF0000)*a1)) + (((src2&0xFF0000)*a2)) + (((src3&0xFF0000)*a3)) + (((src4&0xFF0000)*a4)))>>8)) & 0xFF000000 ;
										ulong g = ((((((src1&0x00FF00)*a1)) + (((src2&0x00FF00)*a2)) + (((src3&0x00FF00)*a3)) + (((src4&0x00FF00)*a4)))&0x00FF0000) * cg) & 0xFF000000;
										ulong b = ((((((src1&0x0000FF)*a1)) + (((src2&0x0000FF)*a2)) + (((src3&0x0000FF)*a3)) + (((src4&0x0000FF)*a4)))&0x0000FF00) * cb) & 0x00FF0000;
										if(a > 250) /* opaque */
											*aDestPixels++ = 0xFF000000 | (r>>8) | (g>>16) | (b>>16);
										else /* blend */
										{
											ulong destPixel = *aDestPixels;
											ulong da = destPixel >> 24;

											ulong dr = (((destPixel&0xFF0000)*da)>>8) & 0xFF0000;
											ulong dg = (((destPixel&0x00FF00)*da)>>8) & 0x00FF00;
											ulong db = (((destPixel&0x0000FF)*da)>>8) & 0x0000FF;

											int finalAlpha = 256 - (((256 - a)*(256 - da))>>8);
											r = ((r + (256-a)*dr)/finalAlpha) & 0xFF0000;
											g = (((g>>8) + (256-a)*dg)/finalAlpha) & 0x00FF00;
											b = (((b>>8) + (256-a)*db)/finalAlpha) & 0x0000FF;

											*aDestPixels++ = ((finalAlpha-1)<<24) | r | g | b;
										}
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
				}
			}
			else
			{
				{
					double aCos = cos(theRot);
					double aSin = sin(theRot);

					int aCosLong = (int) (aCos * 0x10000);
					int aSinLong = (int) (aSin * 0x10000);

					uint32* aDestPixelsRow = GetBits() + ((int)aDestRect.mY * mWidth) + (int)aDestRect.mX;
					int aDestPixelsPitch = mWidth;

					if (theColor == Color::White)
					{

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uint32* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = *(srcptr);
								ulong src2 = *(srcptr+1);
								ulong src3 = *(srcptr+theImage->mWidth);
								ulong src4 = *(srcptr+1+theImage->mWidth);

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									ulong dest = *aDestPixels;
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = aMaxTable[((((src1&0xFF0000)*a1) + ((src2&0xFF0000)*a2) + ((src3&0xFF0000)*a3) + ((src4&0xFF0000)*a4))>>24) + ((dest&0xFF0000)>>16)];
										ulong g = aMaxTable[((((src1&0x00FF00)*a1) + ((src2&0x00FF00)*a2) + ((src3&0x00FF00)*a3) + ((src4&0x00FF00)*a4))>>16) + ((dest&0x00FF00)>>8)];
										ulong b = aMaxTable[((((src1&0x0000FF)*a1) + ((src2&0x0000FF)*a2) + ((src3&0x0000FF)*a3) + ((src4&0x0000FF)*a4))>>8) + (dest&0x0000FF)];

										*aDestPixels++ = (dest & 0xFF000000) | (r<<16) | (g<<8) | b;
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = (theColor.mRed * ca) / 255;
						int cg = (theColor.mGreen * ca) / 255;
						int cb = (theColor.mBlue * ca) / 255;

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uint32* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = *(srcptr);
								ulong src2 = *(srcptr+1);
								ulong src3 = *(srcptr+theImage->mWidth);
								ulong src4 = *(srcptr+1+theImage->mWidth);

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									ulong dest = *aDestPixels;
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong destPixel = *aDestPixels;

										ulong r = aMaxTable[((((((src1&0xFF0000)*a1) + ((src2&0xFF0000)*a2) + ((src3&0xFF0000)*a3) + ((src4&0xFF0000)*a4))>>24)*cr)>>8) + ((dest&0xFF0000)>>16)];
										ulong g = aMaxTable[(((((src1&0x00FF00)*a1) + ((src2&0x00FF00)*a2) + ((src3&0x00FF00)*a3) + ((src4&0x00FF00)*a4))*cg)>>24) + ((dest&0x00FF00)>>8)];
										ulong b = aMaxTable[(((((src1&0x0000FF)*a1) + ((src2&0x0000FF)*a2) + ((src3&0x0000FF)*a3) + ((src4&0x0000FF)*a4))*cb)>>16) + (dest&0x0000FF)];

										*aDestPixels++ = (dest & 0xFF000000) | (r<<16) | (g<<8) | b;
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
				}
			}
		}
		else
		{
			uint32* aColorTable = aMemoryImage->mColorTable;
			uchar* aSrcBits = aMemoryImage->mColorIndices + theSrcRect.mX + theSrcRect.mY*theSrcRect.mWidth;

			if (theDrawMode == Graphics::DRAWMODE_NORMAL)
			{
				{
					double aCos = cos(theRot);
					double aSin = sin(theRot);

					int aCosLong = (int) (aCos * 0x10000);
					int aSinLong = (int) (aSin * 0x10000);

					uint32* aDestPixelsRow = GetBits() + ((int)aDestRect.mY * mWidth) + (int)aDestRect.mX;
					int aDestPixelsPitch = mWidth;

					if (theColor == Color::White)
					{

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uchar* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = aColorTable[*(srcptr)];
								ulong src2 = aColorTable[*(srcptr+1)];
								ulong src3 = aColorTable[*(srcptr+theImage->mWidth)];
								ulong src4 = aColorTable[*(srcptr+1+theImage->mWidth)];

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = (((((src1&0xFF0000)*a1)) + (((src2&0xFF0000)*a2)) + (((src3&0xFF0000)*a3)) + (((src4&0xFF0000)*a4)))&0xFF000000);
										ulong g = (((((src1&0x00FF00)*a1)) + (((src2&0x00FF00)*a2)) + (((src3&0x00FF00)*a3)) + (((src4&0x00FF00)*a4)))&0x00FF0000);
										ulong b = (((((src1&0x0000FF)*a1)) + (((src2&0x0000FF)*a2)) + (((src3&0x0000FF)*a3)) + (((src4&0x0000FF)*a4)))&0x0000FF00);
										if(a > 250) /* opaque */
											*aDestPixels++ = 0xFF000000 | (r>>8) | (g>>8) | (b>>8);
										else /* blend */
										{
											ulong destPixel = *aDestPixels;
											ulong da = destPixel >> 24;

											ulong dr = (((destPixel&0xFF0000)*da)>>8) & 0xFF0000;
											ulong dg = (((destPixel&0x00FF00)*da)>>8) & 0x00FF00;
											ulong db = (((destPixel&0x0000FF)*da)>>8) & 0x0000FF;

											int finalAlpha = 256 - (((256 - a)*(256 - da))>>8);
											r = ((r + (256-a)*dr)/finalAlpha) & 0xFF0000;
											g = ((g + (256-a)*dg)/finalAlpha) & 0x00FF00;
											b = ((b + (256-a)*db)/finalAlpha) & 0x0000FF;

											*aDestPixels++ = ((finalAlpha-1)<<24) | r | g | b;
										}
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = theColor.mRed + 1;
						int cg = theColor.mGreen + 1;
						int cb = theColor.mBlue + 1;

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uchar* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = aColorTable[*(srcptr)];
								ulong src2 = aColorTable[*(srcptr+1)];
								ulong src3 = aColorTable[*(srcptr+theImage->mWidth)];
								ulong src4 = aColorTable[*(srcptr+1+theImage->mWidth)];

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									a1 = (a1*ca)>>8; a2 = (a2*ca)>>8; a3 = (a3*ca)>>8; a4 = (a4*ca)>>8;
									int a = a1+a2+a3+a4;

									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = (cr * (((((src1&0xFF0000)*a1)) + (((src2&0xFF0000)*a2)) + (((src3&0xFF0000)*a3)) + (((src4&0xFF0000)*a4)))>>8)) & 0xFF000000 ;
										ulong g = ((((((src1&0x00FF00)*a1)) + (((src2&0x00FF00)*a2)) + (((src3&0x00FF00)*a3)) + (((src4&0x00FF00)*a4)))&0x00FF0000) * cg) & 0xFF000000;
										ulong b = ((((((src1&0x0000FF)*a1)) + (((src2&0x0000FF)*a2)) + (((src3&0x0000FF)*a3)) + (((src4&0x0000FF)*a4)))&0x0000FF00) * cb) & 0x00FF0000;
										if(a > 250) /* opaque */
											*aDestPixels++ = 0xFF000000 | (r>>8) | (g>>16) | (b>>16);
										else /* blend */
										{
											ulong destPixel = *aDestPixels;
											ulong da = destPixel >> 24;

											ulong dr = (((destPixel&0xFF0000)*da)>>8) & 0xFF0000;
											ulong dg = (((destPixel&0x00FF00)*da)>>8) & 0x00FF00;
											ulong db = (((destPixel&0x0000FF)*da)>>8) & 0x0000FF;

											int finalAlpha = 256 - (((256 - a)*(256 - da))>>8);
											r = ((r + (256-a)*dr)/finalAlpha) & 0xFF0000;
											g = (((g>>8) + (256-a)*dg)/finalAlpha) & 0x00FF00;
											b = (((b>>8) + (256-a)*db)/finalAlpha) & 0x0000FF;

											*aDestPixels++ = ((finalAlpha-1)<<24) | r | g | b;
										}
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
				}
			}
			else
			{
				{
					double aCos = cos(theRot);
					double aSin = sin(theRot);

					int aCosLong = (int) (aCos * 0x10000);
					int aSinLong = (int) (aSin * 0x10000);

					uint32* aDestPixelsRow = GetBits() + ((int)aDestRect.mY * mWidth) + (int)aDestRect.mX;
					int aDestPixelsPitch = mWidth;

					if (theColor == Color::White)
					{

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uchar* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = aColorTable[*(srcptr)];
								ulong src2 = aColorTable[*(srcptr+1)];
								ulong src3 = aColorTable[*(srcptr+theImage->mWidth)];
								ulong src4 = aColorTable[*(srcptr+1+theImage->mWidth)];

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									ulong dest = *aDestPixels;
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong r = aMaxTable[((((src1&0xFF0000)*a1) + ((src2&0xFF0000)*a2) + ((src3&0xFF0000)*a3) + ((src4&0xFF0000)*a4))>>24) + ((dest&0xFF0000)>>16)];
										ulong g = aMaxTable[((((src1&0x00FF00)*a1) + ((src2&0x00FF00)*a2) + ((src3&0x00FF00)*a3) + ((src4&0x00FF00)*a4))>>16) + ((dest&0x00FF00)>>8)];
										ulong b = aMaxTable[((((src1&0x0000FF)*a1) + ((src2&0x0000FF)*a2) + ((src3&0x0000FF)*a3) + ((src4&0x0000FF)*a4))>>8) + (dest&0x0000FF)];

										*aDestPixels++ = (dest & 0xFF000000) | (r<<16) | (g<<8) | b;
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
					else
					{
						int ca = theColor.mAlpha;
						int cr = (theColor.mRed * ca) / 255;
						int cg = (theColor.mGreen * ca) / 255;
						int cb = (theColor.mBlue * ca) / 255;

						for (int y = 0; y < aDestRect.mHeight; y++, aDestPixelsRow += aDestPixelsPitch)
						{
							float aBaseX = ((int)aDestRect.mX) + 0 - theRotCenterX - theX;
							float aBaseY = ((int)aDestRect.mY) + y - theRotCenterY - theY;

							int aU = (int) ((aCos*(aBaseX) - aSin*(aBaseY) + theRotCenterX) * 0x10000);
							int aV = (int) ((aCos*(aBaseY) + aSin*(aBaseX) + theRotCenterY) * 0x10000);

							uint32* aDestPixels = aDestPixelsRow;

							int aLeft = 0;
							int aRight = aDestRect.mWidth - 1;

							int aUInt = (aU >> 16);
							int aVInt = (aV >> 16);

							if (aCosLong <= -0x0001)
							{
								if (aUInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mWidth << 16) - 0x27FFF - aU) / aCosLong;
								if (anEdgeLeft >= aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x07FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aCosLong >= 0x0001)
							{
								if (aUInt >= theSrcRect.mWidth-1)
									continue;

								int anEdgeLeft = (0x10000 - aU) / aCosLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mWidth << 16) - 0x17FFF - aU) / aCosLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aU < 0) || (aU >= (theSrcRect.mWidth - 1) << 16))
								continue;

							if (aSinLong <= -0x0001)
							{
								if (aVInt<0)
									continue;

								int anEdgeLeft = ((theSrcRect.mHeight << 16) - 0x27FFF - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = (0x0000 - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if (aSinLong >= 0x0001)
							{
								if (aVInt >= theSrcRect.mHeight-1)
									continue;

								int anEdgeLeft = (0x10000 - aV) / aSinLong;
								if (anEdgeLeft > aLeft)
									aLeft = anEdgeLeft;

								int anEdgeRight = ((theSrcRect.mHeight << 16) - 0x17FFF - aV) / aSinLong;
								if (anEdgeRight < aRight)
									aRight = anEdgeRight;
							}
							else if ((aV < 0) || (aV >= (theSrcRect.mHeight - 1) << 16))
								continue;

							aU += aLeft * aCosLong;
							aV += aLeft * aSinLong;
							aDestPixels += aLeft;

							int aWidth = theImage->mWidth;
							for (int x = aLeft; x <= aRight; x++)
							{
								int aUInt = (aU >> 16);
								int aVInt = (aV >> 16);

								uchar* srcptr = aSrcBits +
									(aVInt * aWidth) + aUInt;

								int aUFactor = (aU & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
								int aVFactor = (aV & 0xFFFE) + 1; // ditto for aVFactor

								ulong src1 = aColorTable[*(srcptr)];
								ulong src2 = aColorTable[*(srcptr+1)];
								ulong src3 = aColorTable[*(srcptr+theImage->mWidth)];
								ulong src4 = aColorTable[*(srcptr+1+theImage->mWidth)];

								int a1 = ((src1 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a2 = ((src2 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
								int a3 = ((src3 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
								int a4 = ((src4 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;

								{
									ulong dest = *aDestPixels;
									int a = a1+a2+a3+a4;
									if(a==0) /* transparent */
										aDestPixels++;
									else
									{
										ulong destPixel = *aDestPixels;

										ulong r = aMaxTable[((((((src1&0xFF0000)*a1) + ((src2&0xFF0000)*a2) + ((src3&0xFF0000)*a3) + ((src4&0xFF0000)*a4))>>24)*cr)>>8) + ((dest&0xFF0000)>>16)];
										ulong g = aMaxTable[(((((src1&0x00FF00)*a1) + ((src2&0x00FF00)*a2) + ((src3&0x00FF00)*a3) + ((src4&0x00FF00)*a4))*cg)>>24) + ((dest&0x00FF00)>>8)];
										ulong b = aMaxTable[(((((src1&0x0000FF)*a1) + ((src2&0x0000FF)*a2) + ((src3&0x0000FF)*a3) + ((src4&0x0000FF)*a4))*cb)>>16) + (dest&0x0000FF)];

										*aDestPixels++ = (dest & 0xFF000000) | (r<<16) | (g<<8) | b;
									}
								}

								aU += aCosLong;
								aV += aSinLong;
							}
						}

					}
				}
			}
		}

		BitsChanged();
	}
}

void MemoryImage::SlowStretchBlt(Image* theImage, const Rect& theDestRect, const FRect& theSrcRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	uint32* aDestEnd = GetBits() + (mWidth * mHeight);

	MemoryImage* aSrcMemoryImage = theImage->AsMemoryImage();

	if (aSrcMemoryImage != NULL)
	{
		if (aSrcMemoryImage->mColorTable == NULL)
		{
			uint32* aSrcBits = aSrcMemoryImage->GetBits();

			{	
				uint32* aDestBits = GetBits();

				int aSrcRowWidth = aSrcMemoryImage->GetWidth();

				int aSrcXI = (int) floor(theSrcRect.mX);
				int aSrcYI = (int) floor(theSrcRect.mY);
				int aSrcWidthI = (int) ceil(theSrcRect.mWidth + (theSrcRect.mX - aSrcXI));
				int aSrcHeightI = (int) ceil(theSrcRect.mHeight + (theSrcRect.mY - aSrcYI));

				if (aSrcXI<0) aSrcXI = 0;
				if (aSrcYI<0) aSrcYI = 0;
				if (aSrcXI + aSrcWidthI > theImage->mWidth) aSrcWidthI = theImage->mWidth - aSrcXI;
				if (aSrcYI + aSrcHeightI > theImage->mHeight) aSrcHeightI = theImage->mHeight - aSrcYI;
				if (aSrcWidthI<=0 || aSrcHeightI<=0)
					return;

				int aTempDestWidth = theDestRect.mWidth+4;
				int aTempDestHeight = theDestRect.mHeight+4;

				// For holding horizontally resized pixels not vertically (yet)
				uint32* aNewHorzPixels = new uint32[aTempDestWidth*aSrcHeightI*4];

				uint32* aNewHorzPixelsEnd = aNewHorzPixels + (aTempDestWidth*aSrcHeightI*4);

				memset(aNewHorzPixels, 0, aTempDestWidth*aSrcHeightI*4*4);

				int aSrcImageWidth = theImage->GetWidth();

				if (theSrcRect.mWidth >= theDestRect.mWidth)
				{
					double aDestXFactor = theDestRect.mWidth / theSrcRect.mWidth;
					double aDestXOffset = 1.0 + (aSrcXI - theSrcRect.mX) * aDestXFactor;

					// Shrinking			

					for (int aSrcX = 0; aSrcX < aSrcWidthI; aSrcX++)			
					{
						double aDestX1 = aDestXFactor * aSrcX + aDestXOffset;
						double aDestX2 = aDestX1 + aDestXFactor;

						int aDestXI1 = (int) aDestX1;
						int aDestXI2 = (int) aDestX2;

						uint32* s1 = &aSrcBits[aSrcYI*aSrcRowWidth + aSrcXI+aSrcX];

						if (aDestXI1 == aDestXI2)
						{
							uint32* d = &aNewHorzPixels[aDestXI1*4];					
							int aFactor = (int) (257 * aDestXFactor);

							for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
							{
								ulong pixel = *s1;

								*d++ += aFactor * ((pixel      ) & 0xFF);
								*d++ += aFactor * ((pixel >>  8) & 0xFF);
								*d++ += aFactor * ((pixel >> 16) & 0xFF);
								*d++ += aFactor * ((pixel >> 24) & 0xFF);


								d += aTempDestWidth*4 - 4;
								s1 += aSrcRowWidth;
							}					
						}
						else
						{								
							int aFactor1 = (int) (257 * (aDestXI2 - aDestX1));
							int aFactor2 = (int) (257 * (aDestX2 - aDestXI2));

							uint32* d = &aNewHorzPixels[aDestXI1*4];					

							for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
							{
								uint32 pixel = *s1;

								*d++ += aFactor1 * ((pixel      ) & 0xFF);
								*d++ += aFactor1 * ((pixel >>  8) & 0xFF);
								*d++ += aFactor1 * ((pixel >> 16) & 0xFF);
								*d++ += aFactor1 * ((pixel >> 24) & 0xFF);

								*d++ += aFactor2 * ((pixel      ) & 0xFF);
								*d++ += aFactor2 * ((pixel >>  8) & 0xFF);
								*d++ += aFactor2 * ((pixel >> 16) & 0xFF);
								*d++ += aFactor2 * ((pixel >> 24) & 0xFF);


								d += aTempDestWidth*4 - 8;
								s1 += aSrcRowWidth;
							}					
						}
					}
				}
				else
				{
					double aSrcXFactor;
					if (theDestRect.mWidth != 1)
						aSrcXFactor = (theSrcRect.mWidth - 1) / (theDestRect.mWidth - 1);
					else
						aSrcXFactor = (theSrcRect.mWidth) / (theDestRect.mWidth);

					for (int aDestX = 1; aDestX < aTempDestWidth-1; aDestX++)
					{
						uint32* d = &aNewHorzPixels[aDestX*4];

						double aSrcX = (aDestX - 1)*aSrcXFactor + theSrcRect.mX;
						int aSrcXI = (int) aSrcX;

						int aFactor1 = (int) (257 * (1.0 - (aSrcX - aSrcXI)));
						int aFactor2 = (int) (257 - aFactor1);

						uint32* s = &aSrcBits[aSrcYI*aSrcRowWidth+aSrcXI];				

						for (int aDestY = 0; aDestY < aSrcHeightI; aDestY++)
						{
							ulong pixel1 = *s++;
							ulong pixel2 = *s;

							*d++ = (aFactor1 * ((pixel1      ) & 0xFF)) + (aFactor2 * ((pixel2      ) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >>  8) & 0xFF)) + (aFactor2 * ((pixel2 >>  8) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >> 16) & 0xFF)) + (aFactor2 * ((pixel2 >> 16) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >> 24) & 0xFF)) + (aFactor2 * ((pixel2 >> 24) & 0xFF));


							d += aTempDestWidth*4 - 4;
							s += aSrcRowWidth - 1;
						}				
					}
				}

				uint32* aNewPixels = new uint32[aTempDestWidth*aTempDestHeight*4];

				uint32* aNewPixelsEnd = aNewPixels + (aTempDestWidth*aTempDestHeight*4);

				memset(aNewPixels, 0, aTempDestWidth*aTempDestHeight*4*4);

				// Now resize vertically
				if (theSrcRect.mHeight >= theDestRect.mHeight)
				{			
					double aDestYFactor = theDestRect.mHeight / theSrcRect.mHeight;

					double aDestYOffset = 1.0 + (aSrcYI - theSrcRect.mY) * aDestYFactor;

					for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
					{
						double aDestY1 = aDestYFactor * aSrcY + aDestYOffset;
						double aDestY2 = aDestY1 + aDestYFactor;

						int aDestYI1 = (int) floor(aDestY1);
						int aDestYI2 = (int) floor(aDestY2);

						uint32* s = &aNewHorzPixels[aSrcY*aTempDestWidth*4];

						if (aDestYI1 == aDestYI2)
						{
							uint32* d = &aNewPixels[aDestYI1*aTempDestWidth*4];
							int aFactor = (int) (256 * aDestYFactor);

							for (int aSrcX = 0; aSrcX < aTempDestWidth; aSrcX++)
							{												
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;						
							}

						}
						else
						{
							int aFactor1 = (int) (256 * (aDestYI2 - aDestY1));
							int aFactor2 = (int) (256 * (aDestY2 - aDestYI2));					

							uint32* d1 = &aNewPixels[aDestYI1*aTempDestWidth*4];
							uint32* d2 = &aNewPixels[aDestYI2*aTempDestWidth*4];					

							for (int aSrcX = 0; aSrcX < aTempDestWidth; aSrcX++)
							{
								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;
							}

							DBG_ASSERTE(d2 <= aNewPixelsEnd); //198
						}
					}
				}
				else
				{
					double aSrcYFactor; 
					if (theDestRect.mHeight != 1)
						aSrcYFactor = (theSrcRect.mHeight - 1) / (theDestRect.mHeight - 1);
					else
						aSrcYFactor = (theSrcRect.mHeight) / (theDestRect.mHeight);

					for (int aDestY = 1; aDestY < theDestRect.mHeight + 1; aDestY++)			
					{
						uint32* d = &aNewPixels[(aDestY*aTempDestWidth+1)*4];

						double aSrcY = (aDestY-1)*aSrcYFactor + (theSrcRect.mY - ((int) theSrcRect.mY));
						int aSrcYI = (int) aSrcY;

						int aFactor1 = (int) (256 * (1.0 - (aSrcY - aSrcYI)));
						int aFactor2 = 256 - aFactor1;

						uint32* s1 = &aNewHorzPixels[(aSrcYI*aTempDestWidth+1)*4];
						uint32* s2;

						if (aSrcYI == aSrcHeightI - 1)
							s2 = s1;
						else
							s2 = &aNewHorzPixels[((aSrcYI+1)*aTempDestWidth+1)*4];

						for (int aDestX = 1; aDestX < aTempDestWidth-1; aDestX++)	
						{
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);					
						}				
					}
				}


				for (int y = 0; y < theDestRect.mHeight; y++)
				{
					uint32* aDestPixels = &aDestBits[(theDestRect.mY+y)*mWidth+theDestRect.mX];

					for (int x = 0; x < theDestRect.mWidth; x++)				
					{
						uint32 *p = &aNewPixels[((y+1)*aTempDestWidth+x+1)*4];

						int b = (*p++) >> 16;
						int g = (*p++) >> 16;
						int r = (*p++) >> 16;
						int a = (*p++) >> 16;

						/*aDestBits[(theDestRect.mY+y)*mWidth+theDestRect.mX+x] =
							(r) | (g << 8) | (b << 16) | (a << 24);*/

						if (a != 0)
						{		
							uint32 dest = *aDestPixels;
							int aDestAlpha = dest >> 24;
							int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

							a = 255 * a / aNewDestAlpha;
							int oma = 256 - a;


							*(aDestPixels++) = (aNewDestAlpha << 24) |
								(((((dest & 0x0000FF) * oma) >> 8) & 0x0000FF) + (((b * a) >> 8))) |
								(((((dest & 0x00FF00) * oma) >> 8) & 0x00FF00) + (((g * a) >> 8) << 8)) |
								(((((dest & 0xFF0000) * oma) >> 8) & 0xFF0000) + (((r * a) >> 8) << 16));				
						}
						else
							aDestPixels++;
					}
				}

				delete[] aNewPixels;
				delete[] aNewHorzPixels;
			}
		}
		else
		{
			uint32* aColorTable = aSrcMemoryImage->mColorTable;
			uchar* aSrcBits = aSrcMemoryImage->mColorIndices;

			{	
				uint32* aDestBits = GetBits();

				int aSrcRowWidth = aSrcMemoryImage->GetWidth();

				int aSrcXI = (int) floor(theSrcRect.mX);
				int aSrcYI = (int) floor(theSrcRect.mY);
				int aSrcWidthI = (int) ceil(theSrcRect.mWidth + (theSrcRect.mX - aSrcXI));
				int aSrcHeightI = (int) ceil(theSrcRect.mHeight + (theSrcRect.mY - aSrcYI));

				if (aSrcXI<0) aSrcXI = 0;
				if (aSrcYI<0) aSrcYI = 0;
				if (aSrcXI + aSrcWidthI > theImage->mWidth) aSrcWidthI = theImage->mWidth - aSrcXI;
				if (aSrcYI + aSrcHeightI > theImage->mHeight) aSrcHeightI = theImage->mHeight - aSrcYI;
				if (aSrcWidthI<=0 || aSrcHeightI<=0)
					return;

				int aTempDestWidth = theDestRect.mWidth+4;
				int aTempDestHeight = theDestRect.mHeight+4;

				// For holding horizontally resized pixels not vertically (yet)
				uint32* aNewHorzPixels = new uint32[aTempDestWidth*aSrcHeightI*4];

				uint32* aNewHorzPixelsEnd = aNewHorzPixels + (aTempDestWidth*aSrcHeightI*4);

				memset(aNewHorzPixels, 0, aTempDestWidth*aSrcHeightI*4*4);

				int aSrcImageWidth = theImage->GetWidth();

				if (theSrcRect.mWidth >= theDestRect.mWidth)
				{
					double aDestXFactor = theDestRect.mWidth / theSrcRect.mWidth;
					double aDestXOffset = 1.0 + (aSrcXI - theSrcRect.mX) * aDestXFactor;

					// Shrinking			

					for (int aSrcX = 0; aSrcX < aSrcWidthI; aSrcX++)			
					{
						double aDestX1 = aDestXFactor * aSrcX + aDestXOffset;
						double aDestX2 = aDestX1 + aDestXFactor;

						int aDestXI1 = (int) aDestX1;
						int aDestXI2 = (int) aDestX2;

						uchar* s1 = &aSrcBits[aSrcYI*aSrcRowWidth + aSrcXI+aSrcX];

						if (aDestXI1 == aDestXI2)
						{
							uint32* d = &aNewHorzPixels[aDestXI1*4];					
							int aFactor = (int) (257 * aDestXFactor);

							for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
							{
								ulong pixel = aColorTable[*s1];

								*d++ += aFactor * ((pixel      ) & 0xFF);
								*d++ += aFactor * ((pixel >>  8) & 0xFF);
								*d++ += aFactor * ((pixel >> 16) & 0xFF);
								*d++ += aFactor * ((pixel >> 24) & 0xFF);


								d += aTempDestWidth*4 - 4;
								s1 += aSrcRowWidth;
							}					
						}
						else
						{								
							int aFactor1 = (int) (257 * (aDestXI2 - aDestX1));
							int aFactor2 = (int) (257 * (aDestX2 - aDestXI2));

							uint32* d = &aNewHorzPixels[aDestXI1*4];					

							for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
							{
								uint32 pixel = aColorTable[*s1];

								*d++ += aFactor1 * ((pixel      ) & 0xFF);
								*d++ += aFactor1 * ((pixel >>  8) & 0xFF);
								*d++ += aFactor1 * ((pixel >> 16) & 0xFF);
								*d++ += aFactor1 * ((pixel >> 24) & 0xFF);

								*d++ += aFactor2 * ((pixel      ) & 0xFF);
								*d++ += aFactor2 * ((pixel >>  8) & 0xFF);
								*d++ += aFactor2 * ((pixel >> 16) & 0xFF);
								*d++ += aFactor2 * ((pixel >> 24) & 0xFF);


								d += aTempDestWidth*4 - 8;
								s1 += aSrcRowWidth;
							}					
						}
					}
				}
				else
				{
					double aSrcXFactor;
					if (theDestRect.mWidth != 1)
						aSrcXFactor = (theSrcRect.mWidth - 1) / (theDestRect.mWidth - 1);
					else
						aSrcXFactor = (theSrcRect.mWidth) / (theDestRect.mWidth);

					for (int aDestX = 1; aDestX < aTempDestWidth-1; aDestX++)
					{
						uint32* d = &aNewHorzPixels[aDestX*4];

						double aSrcX = (aDestX - 1)*aSrcXFactor + theSrcRect.mX;
						int aSrcXI = (int) aSrcX;

						int aFactor1 = (int) (257 * (1.0 - (aSrcX - aSrcXI)));
						int aFactor2 = (int) (257 - aFactor1);

						uchar* s = &aSrcBits[aSrcYI*aSrcRowWidth+aSrcXI];				

						for (int aDestY = 0; aDestY < aSrcHeightI; aDestY++)
						{
							ulong pixel1 = aColorTable[*s++];
							ulong pixel2 = aColorTable[*s];

							*d++ = (aFactor1 * ((pixel1      ) & 0xFF)) + (aFactor2 * ((pixel2      ) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >>  8) & 0xFF)) + (aFactor2 * ((pixel2 >>  8) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >> 16) & 0xFF)) + (aFactor2 * ((pixel2 >> 16) & 0xFF));
							*d++ = (aFactor1 * ((pixel1 >> 24) & 0xFF)) + (aFactor2 * ((pixel2 >> 24) & 0xFF));


							d += aTempDestWidth*4 - 4;
							s += aSrcRowWidth - 1;
						}				
					}
				}

				uint32* aNewPixels = new uint32[aTempDestWidth*aTempDestHeight*4];

				uint32* aNewPixelsEnd = aNewPixels + (aTempDestWidth*aTempDestHeight*4);

				memset(aNewPixels, 0, aTempDestWidth*aTempDestHeight*4*4);

				// Now resize vertically
				if (theSrcRect.mHeight >= theDestRect.mHeight)
				{			
					double aDestYFactor = theDestRect.mHeight / theSrcRect.mHeight;

					double aDestYOffset = 1.0 + (aSrcYI - theSrcRect.mY) * aDestYFactor;

					for (int aSrcY = 0; aSrcY < aSrcHeightI; aSrcY++)
					{
						double aDestY1 = aDestYFactor * aSrcY + aDestYOffset;
						double aDestY2 = aDestY1 + aDestYFactor;

						int aDestYI1 = (int) floor(aDestY1);
						int aDestYI2 = (int) floor(aDestY2);

						uint32* s = &aNewHorzPixels[aSrcY*aTempDestWidth*4];

						if (aDestYI1 == aDestYI2)
						{
							uint32* d = &aNewPixels[aDestYI1*aTempDestWidth*4];
							int aFactor = (int) (256 * aDestYFactor);

							for (int aSrcX = 0; aSrcX < aTempDestWidth; aSrcX++)
							{												
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;
								*d++ += aFactor * *s++;						
							}

						}
						else
						{
							int aFactor1 = (int) (256 * (aDestYI2 - aDestY1));
							int aFactor2 = (int) (256 * (aDestY2 - aDestYI2));					

							uint32* d1 = &aNewPixels[aDestYI1*aTempDestWidth*4];
							uint32* d2 = &aNewPixels[aDestYI2*aTempDestWidth*4];					

							for (int aSrcX = 0; aSrcX < aTempDestWidth; aSrcX++)
							{
								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;

								*d1++ += aFactor1 * *s;
								*d2++ += aFactor2 * *s++;
							}

							DBG_ASSERTE(d2 <= aNewPixelsEnd); //198
						}
					}
				}
				else
				{
					double aSrcYFactor; 
					if (theDestRect.mHeight != 1)
						aSrcYFactor = (theSrcRect.mHeight - 1) / (theDestRect.mHeight - 1);
					else
						aSrcYFactor = (theSrcRect.mHeight) / (theDestRect.mHeight);

					for (int aDestY = 1; aDestY < theDestRect.mHeight + 1; aDestY++)			
					{
						uint32* d = &aNewPixels[(aDestY*aTempDestWidth+1)*4];

						double aSrcY = (aDestY-1)*aSrcYFactor + (theSrcRect.mY - ((int) theSrcRect.mY));
						int aSrcYI = (int) aSrcY;

						int aFactor1 = (int) (256 * (1.0 - (aSrcY - aSrcYI)));
						int aFactor2 = 256 - aFactor1;

						uint32* s1 = &aNewHorzPixels[(aSrcYI*aTempDestWidth+1)*4];
						uint32* s2;

						if (aSrcYI == aSrcHeightI - 1)
							s2 = s1;
						else
							s2 = &aNewHorzPixels[((aSrcYI+1)*aTempDestWidth+1)*4];

						for (int aDestX = 1; aDestX < aTempDestWidth-1; aDestX++)	
						{
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);
							*d++ = (aFactor1 * *s1++) + (aFactor2 * *s2++);					
						}				
					}
				}


				for (int y = 0; y < theDestRect.mHeight; y++)
				{
					uint32* aDestPixels = &aDestBits[(theDestRect.mY+y)*mWidth+theDestRect.mX];

					for (int x = 0; x < theDestRect.mWidth; x++)				
					{
						uint32 *p = &aNewPixels[((y+1)*aTempDestWidth+x+1)*4];

						int b = (*p++) >> 16;
						int g = (*p++) >> 16;
						int r = (*p++) >> 16;
						int a = (*p++) >> 16;

						/*aDestBits[(theDestRect.mY+y)*mWidth+theDestRect.mX+x] =
							(r) | (g << 8) | (b << 16) | (a << 24);*/

						if (a != 0)
						{		
							uint32 dest = *aDestPixels;
							int aDestAlpha = dest >> 24;
							int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

							a = 255 * a / aNewDestAlpha;
							int oma = 256 - a;


							*(aDestPixels++) = (aNewDestAlpha << 24) |
								(((((dest & 0x0000FF) * oma) >> 8) & 0x0000FF) + (((b * a) >> 8))) |
								(((((dest & 0x00FF00) * oma) >> 8) & 0x00FF00) + (((g * a) >> 8) << 8)) |
								(((((dest & 0xFF0000) * oma) >> 8) & 0xFF0000) + (((r * a) >> 8) << 16));				
						}
						else
							aDestPixels++;
					}
				}

				delete[] aNewPixels;
				delete[] aNewHorzPixels;
			}
		}

		BitsChanged();
	}
}

void MemoryImage::FastStretchBlt(Image* theImage, const Rect& theDestRect, const FRect& theSrcRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	MemoryImage* aSrcMemoryImage = theImage->AsMemoryImage();

	if (aSrcMemoryImage != NULL)
	{
		uint32* aDestPixelsRow = GetBits() + (theDestRect.mY * mWidth) + theDestRect.mX;
		uint32* aSrcPixelsRow = aSrcMemoryImage->GetBits();

		double aSrcY = theSrcRect.mY;

		double anAddX = theSrcRect.mWidth / theDestRect.mWidth;
		double anAddY = theSrcRect.mHeight / theDestRect.mHeight;

		if (theColor == Color::White)
		{
			for (int y = 0; y < theDestRect.mHeight; y++)
			{
				double aSrcX = theSrcRect.mX;

				uint32* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theDestRect.mWidth; x++)
				{
					aSrcX += anAddX;

					uint32* aSrcPixels = aSrcPixelsRow + ((int) aSrcX) + (aSrcMemoryImage->mWidth * ((int) aSrcY));
					uint32 src = *aSrcPixels;

					uint32 dest = *aDestPixels;

					int a = src >> 24;

					if (a != 0)
					{
						int aDestAlpha = dest >> 24;
						int aNewDestAlpha = aDestAlpha + ((255 - aDestAlpha) * a) / 255;

						a = 255 * a / aNewDestAlpha;

						int oma = 256 - a;

						*(aDestPixels++) = (aNewDestAlpha << 24) |
							((((dest & 0x0000FF) * oma) >> 8) + (((src & 0x0000FF) * a) >> 8) & 0x0000FF) |
							((((dest & 0x00FF00) * oma) >> 8) + (((src & 0x00FF00) * a) >> 8) & 0x00FF00) |
							((((dest & 0xFF0000) * oma) >> 8) + (((src & 0xFF0000) * a) >> 8) & 0xFF0000);
					}
					else
						aDestPixels++;
				}

				aDestPixelsRow += mWidth;
				aSrcY += anAddY;
			}
		}
	}

	BitsChanged();
}

void MemoryImage::BltStretched(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch, bool mirror)
{
	if (mirror)
		return;

	theImage->mDrawn = true;

	Rect aDestRect;
	FRect aSrcRect;

	if (!StretchBltClipHelper(theSrcRect, theClipRect, theDestRect, aSrcRect, aDestRect))
		return;

	if (fastStretch)
		FastStretchBlt(theImage, aDestRect, aSrcRect, theColor, theDrawMode);
	else
		SlowStretchBlt(theImage, aDestRect, aSrcRect, theColor, theDrawMode);
}

void MemoryImage::BltTrianglesTexHelper(Image *theTexture, const TriVertex theVertices[][3], int theNumTriangles, const Rect &theClipRect, const Color &theColor, int theDrawMode, void *theSurface, int theBytePitch, int thePixelFormat, float tx, float ty, bool blend)
{
	MemoryImage *anImage = theTexture ? theTexture->AsMemoryImage() : NULL;

	for (int i=0; i<theNumTriangles; i++)
	{
		bool vertexColor = false;

		SWHelper::XYZStruct aVerts[3];
		for (int j=0; j<3; j++)
		{
			aVerts[j].mX = theVertices[i][j].x + tx;
			aVerts[j].mY = theVertices[i][j].y + ty;
			aVerts[j].mU = theVertices[i][j].u;
			aVerts[j].mV = theVertices[i][j].v;
			aVerts[j].mDiffuse = theVertices[i][j].color;

			if (aVerts[j].mDiffuse!=0)
				vertexColor = true;
		}

		SWHelper::SWDrawShape(aVerts, 3, anImage, theColor, theDrawMode, theClipRect, theSurface, theBytePitch, thePixelFormat, blend, vertexColor);
	}
}

void MemoryImage::BltMatrixHelper(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, void *theSurface, int theBytePitch, int thePixelFormat, bool blend)
{
	MemoryImage *anImage = theImage ? theImage->AsMemoryImage() : NULL;
	if (anImage==NULL)
		return;

	float w2 = theSrcRect.mWidth/2.0f;
	float h2 = theSrcRect.mHeight/2.0f;

	float u0 = (float)theSrcRect.mX/theImage->mWidth;
	float u1 = (float)(theSrcRect.mX + theSrcRect.mWidth)/theImage->mWidth;
	float v0 = (float)theSrcRect.mY/theImage->mHeight;
	float v1 = (float)(theSrcRect.mY + theSrcRect.mHeight)/theImage->mHeight;

	SWHelper::XYZStruct aVerts[4] =
	{
		{ -w2,	-h2,	u0, v0, 0xFFFFFFFF },
		{ w2,	-h2,	u1,	v0,	0xFFFFFFFF },
		{ -w2,	h2,		u0,	v1,	0xFFFFFFFF },
		{ w2,	h2,		u1,	v1,	0xFFFFFFFF }
	};

	for (int i=0; i<4; i++)
	{
		SexyVector3 v(aVerts[i].mX, aVerts[i].mY, 1);
		v = theMatrix*v;
		aVerts[i].mX = v.x - 0.5f + x;
		aVerts[i].mY = v.y - 0.5f + y;
	}

	SWHelper::SWDrawShape(aVerts, 4, anImage, theColor, theDrawMode, theClipRect, theSurface, theBytePitch, thePixelFormat, blend, false);
}

void MemoryImage::BltMatrix(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, bool blend)
{
	theImage->mDrawn = true;

	uint32* aSurface = GetBits();
	int aPitch = mWidth*4;
	int aFormat = 0x8888;
	if (mForcedMode && !mHasAlpha && !mHasTrans)
		aFormat = 0x888;

	BltMatrixHelper(theImage,x,y,theMatrix,theClipRect,theColor,theDrawMode,theSrcRect,aSurface,aPitch,aFormat,blend);
	BitsChanged();
}

void MemoryImage::BltTriangles(Image* theImage, const TriVertex theVertices[][3], int theNumTriangles, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, const Rect* theClipRect)
{
	theImage->mDrawn = true;

	uint32* aSurface = GetBits();

	int aPitch = mWidth*4;
	int aFormat = 0x8888;
	if (mForcedMode && !mHasAlpha && !mHasTrans)
		aFormat = 0x888;

	BltTrianglesTexHelper(theImage,theVertices,theNumTriangles,*theClipRect,theColor,theDrawMode,aSurface,aPitch,aFormat,tx,ty,blend);
	BitsChanged();
}

void MemoryImage::BltMatrix2(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, bool blend, bool center)
{
	BltMatrix(theImage, x, y, theMatrix, theClipRect, theColor, theDrawMode, theSrcRect, blend);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(MemoryImage);
