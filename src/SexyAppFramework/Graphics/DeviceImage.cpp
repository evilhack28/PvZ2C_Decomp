//
//  DeviceImage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "DeviceImage.h"
#include "MemoryImage.h"
#include "IGraphicsDriver.h"
#include "DeviceSurface.h"
#include "SexyAppBase.h"
#include "SexyCache.h"
#include "NativeDisplay.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

DeviceImage::DeviceImage(SexyAppBase* theApp) :
	MemoryImage(theApp)
{
	mDriver = theApp->mGraphicsDriver;
	Init();
}

DeviceImage::DeviceImage(IGraphicsDriver* theDriver) :
	MemoryImage(gSexyAppBase)
{
	mDriver = theDriver;
	Init();
}

DeviceImage::DeviceImage() :
	MemoryImage(gSexyAppBase)
{
	mDriver = gSexyAppBase->mGraphicsDriver;
	Init();
}

DeviceImage::~DeviceImage()
{
	delete mSurface;
	mDriver->RemoveDeviceImage(this);
	if (mpCachedImageDrawInfo)
	{
		delete mpCachedImageDrawInfo;
		mpCachedImageDrawInfo = NULL;
	}
}

/////////////// Logic ///////////////

void DeviceImage::AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
}

bool DeviceImage::Palletize()
{
	return false;
}

void DeviceImage::Init()
{
	mSurface = NULL;
	if (mDriver)
		mDriver->AddDeviceImage(this);
	mpCachedImageDrawInfo = NULL;
	mNoLock = false;
	mWantDeviceSurface = false;
	mDrawToBits = false;
	mSurfaceSet = false;
	mLockCount = 0;
	mScalePercent = 1.0f;
}

void DeviceImage::BltMatrix2(Image* theImage, float x, float y, const SexyMatrix3 & theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect & theSrcRect, bool blend, bool center)
{
	BltMatrix(theImage, x, y, theMatrix, theClipRect, theColor, theDrawMode, theSrcRect, blend);
}

void DeviceImage::ReInit()
{
	MemoryImage::ReInit();

	if (mWantDeviceSurface)
		GenerateDeviceSurface();
}

bool DeviceImage::GenerateDeviceSurface()
{
	if (mSurface != NULL)
		return false;

	DeviceSurface* aSurface = mDriver->CreateDeviceSurface();
	if (aSurface == NULL)
		return false;
	aSurface->mImageFlags = GetImageFlags();
	bool aResult = aSurface->GenerateDeviceSurface(this);
	mSurface = aSurface;
	return aResult;
}

void DeviceImage::DeleteDeviceSurface()
{
	if (mSurface != NULL)
	{
		if ((mColorTable == NULL) && (mBits == NULL) && (GetRenderData() == NULL))
			GetBits();
		delete mSurface;
		mSurface = NULL;
	}
}

bool DeviceImage::LockSurface()
{
	if (mDriver->Is3D() && HasImageFlag(ImageFlag_RenderTarget))
		return false;

	if (mLockCount == 0)
	{
		if (mSurface == NULL)
			GenerateDeviceSurface();
		if (mSurface == NULL)
			return false;

		if (!mSurface->Lock(&mLockedSurfaceDesc))
			return false;
	}

	mLockCount++;
	return true;
}

bool DeviceImage::UnlockSurface()
{
	if (mDriver->Is3D() && HasImageFlag(ImageFlag_RenderTarget))
		return false;

	--mLockCount;

	if (mLockCount == 0)
		mSurface->Unlock(NULL);

	return true;
}

void DeviceImage::SetSurface(void* theSurface)
{
	mSurfaceSet = true;
	if (mSurface)
	{
		int aVersion = mDriver->GetVersion();
		if (mSurface->GetVersion() != aVersion)
		{
			delete mSurface;
			mSurface = NULL;
		}
	}
	if (theSurface)
	{
		if (!mSurface)
			mSurface = mDriver->CreateDeviceSurface();
		mSurface->SetSurface(theSurface);
		mSurface->GetDimensions(&mWidth, &mHeight);
		mNoLock = false;
	}
	else
	{
		if (mSurface)
		{
			delete mSurface;
			mSurface = NULL;
		}
		mHeight = 0;
		mWidth = 0;

		mNoLock = true;
	}
}

void DeviceImage::PurgeBits()
{
	if (mSurfaceSet)
		return;

	mPurgeBits = true;

	CommitBits();

	if (!mApp->Is3DAccelerated())
	{
		if ((mWantDeviceSurface) && (GenerateDeviceSurface()))
		{
			delete [] mBits;
			mBits = NULL;

			delete [] mColorIndices;
			mColorIndices = NULL;

			delete [] mColorTable;
			mColorTable = NULL;

			return;
		}
	}
	else
	{
		if (mSurface != NULL)
		{
			GetBits();
			DeleteDeviceSurface();
		}
	}

	MemoryImage::PurgeBits();
}

void DeviceImage::FillRect(const Rect& theRect, const Color& theColor, int theDrawMode)
{
	CommitBits();

	if ((mDrawToBits) || (mHasAlpha) || (mHasTrans) || (mDriver->Is3D()))
	{
		MemoryImage::FillRect(theRect, theColor, theDrawMode);
		return;
	}

	switch (theDrawMode)
	{
	case Graphics::DRAWMODE_NORMAL:
		NormalFillRect(theRect, theColor);
		break;
	case Graphics::DRAWMODE_ADDITIVE:
		AdditiveFillRect(theRect, theColor);
		break;
	}

	DeleteAllNonSurfaceData();
}

void DeviceImage::DeleteNativeData()
{
	if (mSurfaceSet)
		return;

	MemoryImage::DeleteNativeData();
	DeleteDeviceSurface();
}

void DeviceImage::DeleteExtraBuffers()
{
	if (mSurfaceSet)
		return;

	MemoryImage::DeleteExtraBuffers();
	DeleteDeviceSurface();
}

void DeviceImage::DeleteAllNonSurfaceData()
{
	delete [] mBits;
	mBits = NULL;

	delete [] mNativeAlphaData;
	mNativeAlphaData = NULL;

	delete [] mRLAdditiveData;
	mRLAdditiveData = NULL;

	delete [] mRLAlphaData;
	mRLAlphaData = NULL;

	delete [] mColorTable;
	mColorTable = NULL;

	delete [] mColorIndices;
	mColorIndices = NULL;
}

void DeviceImage::CommitBits()
{
	if (mSurface == NULL)
		MemoryImage::CommitBits();
}

void DeviceImage::Create(int theWidth, int theHeight)
{
	delete [] mBits;

	mWidth = theWidth;
	mHeight = theHeight;

	mBits = NULL;

	BitsChanged();
}

void DeviceImage::BitsChanged()
{
	MemoryImage::BitsChanged();

	delete mSurface;
	mSurface = NULL;
}

uint32* DeviceImage::GetBits(int i_x, int i_y, int i_width, int i_height)
{
	if (mBits == NULL)
	{
		if (mSurface == NULL)
			return MemoryImage::GetBits(i_x, i_y, i_width, i_height);

		if (mNoLock)
			return NULL;

		mBits = mSurface->GetBits(this);
	}

	return mBits;
}

void DeviceImage::NormalFillRect(const Rect& theRect, const Color& theColor)
{
	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	uint32 aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint32 aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint32 aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	uint32 aRRoundAdd = aRMask;
	uint32 aGRoundAdd = aGMask;
	uint32 aBRoundAdd = aBMask;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		if (theColor.mAlpha == 255)
		{
			ushort aColor =
				((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask);

			ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ushort* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
					*(aDestPixels++) = aColor;

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
			}
		}
		else
		{
			ushort src =
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				ushort* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
				{
					ushort dest = *aDestPixels;

					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				}

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		if (theColor.mAlpha == 255)
		{
			uint32 aColor =
				((((theColor.mRed * aRMask)) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask)) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask)) >> 8) & aBMask);

			uint32* aDestPixelsRow = ((uint32*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				uint32* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
					*(aDestPixels++) = aColor;

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
			}
		}
		else
		{
			uint32 src =
				((((((theColor.mRed * theColor.mAlpha + 0x7F) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x7F) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x7F) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			uint32* aDestPixelsRow = ((uint32*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

			for (int y = 0; y < theRect.mHeight; y++)
			{
				uint32* aDestPixels = aDestPixelsRow;

				for (int x = 0; x < theRect.mWidth; x++)
				{
					uint32 dest = *aDestPixels;

					*(aDestPixels++) = src +
						(((((dest & aRMask) * oma)) >> 8) & aRMask) +
						(((((dest & aGMask) * oma)) >> 8) & aGMask) +
						(((((dest & aBMask) * oma)) >> 8) & aBMask);
				}

				aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
			}
		}
	}

	UnlockSurface();
}

void DeviceImage::AdditiveFillRect(const Rect& theRect, const Color& theColor)
{
	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	uint32 aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint32 aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint32 aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	uint32 aRRoundAdd = aRMask >> 1;
	uint32 aGRoundAdd = aGMask >> 1;
	uint32 aBRoundAdd = aBMask >> 1;

	int aRedShift = mDriver->GetNativeDisplayInfo()->mRedShift;
	int aGreenShift = mDriver->GetNativeDisplayInfo()->mGreenShift;
	int aBlueShift = mDriver->GetNativeDisplayInfo()->mBlueShift;

	int* aMaxRedTable = mDriver->GetNativeDisplayInfo()->mRedAddTable;
	int* aMaxGreenTable = mDriver->GetNativeDisplayInfo()->mGreenAddTable;
	int* aMaxBlueTable = mDriver->GetNativeDisplayInfo()->mBlueAddTable;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mRedBits);
		ushort gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mGreenBits);
		ushort bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mBlueBits);

		ushort* aDestPixelsRow = ((ushort*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/2) + theRect.mX;

		for (int y = 0; y < theRect.mHeight; y++)
		{
			ushort* aDestPixels = aDestPixelsRow;

			for (int x = 0; x < theRect.mWidth; x++)
			{
				ushort dest = *aDestPixels;

				int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);
			}

			aDestPixelsRow += mLockedSurfaceDesc.lPitch/2;
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint32 rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mRedBits);
		uint32 gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mGreenBits);
		uint32 bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mBlueBits);

		uint32* aDestPixelsRow = ((uint32*) mLockedSurfaceDesc.lpSurface) + (theRect.mY * mLockedSurfaceDesc.lPitch/4) + theRect.mX;

		for (int y = 0; y < theRect.mHeight; y++)
		{
			uint32* aDestPixels = aDestPixelsRow;

			for (int x = 0; x < theRect.mWidth; x++)
			{
				uint32 dest = *aDestPixels;

				int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);
			}

			aDestPixelsRow += mLockedSurfaceDesc.lPitch/4;
		}
	}

	UnlockSurface();
}

void DeviceImage::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode, bool antiAlias)
{
	if ((mDrawToBits) || (mHasAlpha) || (mHasTrans) || (mDriver->Is3D()))
	{
		MemoryImage::DrawLine(theStartX, theStartY, theEndX, theEndY, theColor, theDrawMode, antiAlias);
		return;
	}

	if (theStartY == theEndY)
	{
		int aStartX = std::min(theStartX, theEndX);
		int aEndX = std::max(theStartX, theEndX);

		FillRect(Rect(aStartX, theStartY, aEndX - aStartX + 1, 1), theColor, theDrawMode);
		return;
	}
	else if (theStartX == theEndX)
	{
		int aStartY = std::min(theStartY, theEndY);
		int aEndY = std::max(theStartY, theEndY);

		FillRect(Rect(theStartX, aStartY, 1, aEndY - aStartY + 1), theColor, theDrawMode);
		return;
	}

	CommitBits();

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

	DeleteAllNonSurfaceData();
}

void DeviceImage::Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	CommitBits();

	if ((mDrawToBits) || (mHasAlpha) || (mHasTrans) || (mDriver->Is3D()))
	{
		MemoryImage::Blt(theImage, theX, theY, theSrcRect, theColor, theDrawMode);
		return;
	}

	switch (theDrawMode)
	{
	case Graphics::DRAWMODE_NORMAL:
		NormalBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	case Graphics::DRAWMODE_ADDITIVE:
		AdditiveBlt(theImage, theX, theY, theSrcRect, theColor);
		break;
	}

	DeleteAllNonSurfaceData();
}

void DeviceImage::BltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode)
{
	CommitBits();

	switch (theDrawMode)
	{
	case Graphics::DRAWMODE_NORMAL:
		NormalBltMirror(theImage, theX, theY, theSrcRect, theColor);
		break;
	case Graphics::DRAWMODE_ADDITIVE:
		AdditiveBltMirror(theImage, theX, theY, theSrcRect, theColor);
		break;
	}

	DeleteAllNonSurfaceData();
}

void DeviceImage::BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode)
{
	theImage->mDrawn = true;

	CommitBits();

	BltRotated(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode, 0, 0, 0);
}

void DeviceImage::BltMatrix(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, bool blend)
{
	theImage->mDrawn = true;

	if (!LockSurface())
	{
		MemoryImage::BltMatrix(theImage, x, y, theMatrix, theClipRect, theColor, theDrawMode, theSrcRect, blend);
		return;
	}

	int aPixelFormat;
	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
		aPixelFormat = 0x888;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0xf800 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x07e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x565;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0x7c00 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x03e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x555;

	BltMatrixHelper(theImage, x, y, theMatrix, theClipRect, theColor, theDrawMode, theSrcRect, mLockedSurfaceDesc.lpSurface, mLockedSurfaceDesc.lPitch, aPixelFormat, blend);

	UnlockSurface();

	DeleteAllNonSurfaceData();
}

void DeviceImage::BltTriangles(Image* theImage, const TriVertex theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float tx, float ty, bool blend, const Rect* theClipRect)
{
	theImage->mDrawn = true;

	if (!LockSurface())
		return;

	int aPixelFormat;
	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
		aPixelFormat = 0x888;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0xf800 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x07e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x565;
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask == 0x7c00 && mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask == 0x03e0 && mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask == 0x001f)
		aPixelFormat = 0x555;

	BltTrianglesTexHelper(theImage, theVertices, theNumTriangles, *theClipRect, theColor, theDrawMode, mLockedSurfaceDesc.lpSurface, mLockedSurfaceDesc.lPitch, aPixelFormat, tx, ty, blend);

	UnlockSurface();

	DeleteAllNonSurfaceData();
}

bool DeviceImage::CheckCache(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.CheckData(theSrcFile, theAltData == "*" ? theAltData : "DDImage5:" + theAltData);
}

bool DeviceImage::SetCacheUpToDate(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.SetUpToDate(theSrcFile, theAltData == "*" ? theAltData : "DDImage5:" + theAltData);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(DeviceImage);
