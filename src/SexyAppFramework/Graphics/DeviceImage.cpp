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

void DeviceImage::NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;

	double aMinX = std::min(theStartX, theEndX);
	double aMinY = std::min(theStartY, theEndY);
	double aMaxX = std::max(theStartX, theEndX);
	double aMaxY = std::max(theStartY, theEndY);

	if (!LockSurface())
		return;	

	uint32 aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint32 aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint32 aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	uint32 aRRoundAdd = aRMask >> 1;
	uint32 aGRoundAdd = aGMask >> 1;
	uint32 aBRoundAdd = aBMask >> 1;
	
	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		if (theColor.mAlpha == 255)
		{
			ushort aColor = (ushort)
				(((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask));

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/2;
			int aRowAdd = aRowWidth;

			if (fabs(dv) < fabs(dh))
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

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels++;

				aCurY = (int) theStartY;
				aCurX = (int) theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;
				
				G += DeltaG2 * (theStartY - (int) theStartY);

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
					
					*aDestPixels = aColor;

					aCurX++;
					aDestPixels++;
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

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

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
					
					*aDestPixels = aColor;

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
		else
		{
			ushort src = 
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/2;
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

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				ushort dest = *aDestPixels;
				*(aDestPixels++) = src + 
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);				

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartY - (int) theStartY);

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
					*(aDestPixels++) = src + 
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);					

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

				ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;
				ushort dest = *aDestPixels;
				*aDestPixels = src + 
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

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
					*aDestPixels = src + 
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		if (theColor.mAlpha == 255)
		{
			uint32 aColor = 
				((((theColor.mRed * aRMask) + aRRoundAdd) >> 8) & aRMask) |
				((((theColor.mGreen * aGMask) + aGRoundAdd) >> 8) & aGMask) |
				((((theColor.mBlue * aBMask) + aBRoundAdd) >> 8) & aBMask);

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/4;
			int aRowAdd = aRowWidth;;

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

				uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels++;

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartY - (int) theStartY);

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
					
					*aDestPixels = aColor;

					aCurX++;
					aDestPixels++;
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

				uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				*aDestPixels = aColor;
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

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
					
					*aDestPixels = aColor;

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
		else
		{
			uint32 src = 
				((((((theColor.mRed * theColor.mAlpha + 0x80) >> 8) * aRMask) + aRRoundAdd) >> 8) & aRMask) +
				((((((theColor.mGreen * theColor.mAlpha + 0x80) >> 8) * aGMask) + aGRoundAdd) >> 8) & aGMask) +
				((((((theColor.mBlue * theColor.mAlpha + 0x80) >> 8) * aBMask) + aBRoundAdd) >> 8) & aBMask);
			int oma = 256 - theColor.mAlpha;

			double dv = theEndY - theStartY;
			double dh = theEndX - theStartX;
			int minG, maxG, G, DeltaG1, DeltaG2;
			double swap;
			int inc = 1;
			int aCurX;
			int aCurY;
			int aRowWidth = mLockedSurfaceDesc.lPitch/4;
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

				uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				uint32 dest = *aDestPixels;
				*(aDestPixels++) = src + 
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);				

				aCurY = theStartY;
				aCurX = theStartX + 1;

				G = 2 * dv - dh;
				DeltaG1 = 2 * (dv - dh);
				DeltaG2 = 2 * dv;

				G += DeltaG2 * (theStartX - (int) theStartX);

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
					*(aDestPixels++) = src + 
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);					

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

				uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
				uint32 dest = *aDestPixels;
				*aDestPixels = src + 
					(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
					(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
					(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);
				aDestPixels += aRowAdd;

				aCurX = theStartX;
				aCurY = theStartY + 1;

				G = 2 * dh - dv;
				minG = maxG = G;
				DeltaG1 = 2 * ( dh - dv );
				DeltaG2 = 2 * dh;

				G += DeltaG2 * (theStartX - (int) theStartX);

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
					*aDestPixels = src + 
						(((((dest & aRMask) * oma) + aRRoundAdd) >> 8) & aRMask) +
						(((((dest & aGMask) * oma) + aGRoundAdd) >> 8) & aGMask) +
						(((((dest & aBMask) * oma) + aBRoundAdd) >> 8) & aBMask);

					aCurY++;
					aDestPixels += aRowAdd;
				}
			}
		}
	}

	UnlockSurface();
}

void DeviceImage::AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;

	double aMinX = std::min(theStartX, theEndX);
	double aMinY = std::min(theStartY, theEndY);
	double aMaxX = std::max(theStartX, theEndX);
	double aMaxY = std::max(theStartY, theEndY);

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

		double dv = theEndY - theStartY;
		double dh = theEndX - theStartX;
		int minG, maxG, G, DeltaG1, DeltaG2;
		double swap;
		int inc = 1;
		int aCurX;
		int aCurY;
		int aRowWidth = mLockedSurfaceDesc.lPitch/2;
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

			ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
			ushort dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*(aDestPixels++) =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aCurY = theStartY;
			aCurX = theStartX + 1;

			G = 2 * dv - dh;
			DeltaG1 = 2 * (dv - dh);
			DeltaG2 = 2 * dv;

			G += DeltaG2 * (theStartY - (int) theStartY);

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

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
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

			ushort* aDestPixels = ((ushort*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/2) + (int) theStartX;

			ushort dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*aDestPixels =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aDestPixels += aRowAdd;

			aCurX = theStartX;
			aCurY = theStartY + 1;

			G = 2 * dh - dv;
			minG = maxG = G;
			DeltaG1 = 2 * ( dh - dv );
			DeltaG2 = 2 * dh;

			G += DeltaG2 * (theStartX - (int) theStartX);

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

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*aDestPixels =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurY++;
				aDestPixels += aRowAdd;
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint32 rc = ((theColor.mRed * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mRedBits);
		uint32 gc = ((theColor.mGreen * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mGreenBits);
		uint32 bc = ((theColor.mBlue * theColor.mAlpha) / 255) >> (8-mDriver->GetNativeDisplayInfo()->mBlueBits);

		double dv = theEndY - theStartY;
		double dh = theEndX - theStartX;
		int minG, maxG, G, DeltaG1, DeltaG2;
		double swap;
		int inc = 1;
		int aCurX;
		int aCurY;
		int aRowWidth = mLockedSurfaceDesc.lPitch/4;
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

			uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * aRowWidth) + (int) theStartX;
			uint32 dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*(aDestPixels++) =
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

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*(aDestPixels++) =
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

			uint32* aDestPixels = ((uint32*) mLockedSurfaceDesc.lpSurface) + ((int) theStartY * mLockedSurfaceDesc.lPitch/4) + (int) theStartX;

			uint32 dest = *aDestPixels;

			int r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
			int g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
			int b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

			*aDestPixels =
				(r << aRedShift) |
				(g << aGreenShift) |
				(b << aBlueShift);

			aDestPixels += aRowAdd;

			aCurX = theStartX;
			aCurY = theStartY + 1;

			G = 2 * dh - dv;
			minG = maxG = G;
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

				r = aMaxRedTable[((dest & aRMask) >> aRedShift) + rc];
				g = aMaxGreenTable[((dest & aGMask) >> aGreenShift) + gc];
				b = aMaxBlueTable[((dest & aBMask) >> aBlueShift) + bc];

				*aDestPixels =
					(r << aRedShift) |
					(g << aGreenShift) |
					(b << aBlueShift);

				aCurY++;
				aDestPixels += aRowAdd;
			}
		}
	}

	UnlockSurface();
}

void DeviceImage::NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	uint32 aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint32 aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint32 aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;
	uint32 color = (((theColor.mRed * aRMask) >> 8) & aRMask) |
				(((theColor.mGreen * aGMask) >> 8) & aGMask) |
				(((theColor.mBlue * aBMask) >> 8) & aBMask);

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

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint32* aBits = (uint32*)mLockedSurfaceDesc.lpSurface;
		if (theColor.mAlpha != 255)
		{
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(uint32);

			{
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
						*(aDestPixels) =
								((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
							*(aDestPixels) =
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
								*(aDestPixels+STRIDE) =
										((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
										((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
						*(aDestPixels) =
								((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
							*(aDestPixels) =
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
						if (aX0 < STRIDE-1)
						{
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								*(aDestPixels+aXinc) =
										((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
										((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
					*(aDestPixels) =
							((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
			}
		}
		else
		{
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(uint32);

			{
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
						*(aDestPixels) =
								((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
							*(aDestPixels) =
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
								*(aDestPixels+STRIDE) =
										((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
										((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
						*(aDestPixels) =
								((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
								((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
							*(aDestPixels) =
									((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
									((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
						if (aX0 < STRIDE-1)
						{
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								*(aDestPixels+aXinc) =
										((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
										((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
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
					*(aDestPixels) =
							((((color & 0xFF00FF) * a + (dest & 0xFF00FF) * oma) >> 8) & 0xFF00FF) |
							((((color & 0x00FF00) * a + (dest & 0x00FF00) * oma) >> 8) & 0x00FF00);
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort* aBits = (ushort*)mLockedSurfaceDesc.lpSurface;
		if (aGMask == 0x3E0)
		{
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(ushort);
			if (theColor.mAlpha != 255)
			{
				ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
				ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
				if (dx >= dy)
				{
					uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
							uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
								uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
									uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
									*(aDestPixels+STRIDE) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
							uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
								uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aX0 < STRIDE-1)
						{
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
									uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
									*(aDestPixels+aXinc) = (_src | (_src>>16)) + (_dest | (_dest>>16));
								}
							}
						}
					}
				}
				aDestPixels = &aBits[aY1*STRIDE + aX1];
				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
				int oma = 256 - a;
				ushort dest = *aDestPixels;
				if (a != 0)
					{
						a >>= 3;
						oma >>= 3;
						uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
						uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
						*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
					}
			}
			else
			{
				ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
				ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
				if (dx >= dy)
				{
					uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = aWeight;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
							uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
								uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
									uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
									*(aDestPixels+STRIDE) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
							uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
								uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aX0 < STRIDE-1)
						{
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
									uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
									*(aDestPixels+aXinc) = (_src | (_src>>16)) + (_dest | (_dest>>16));
								}
							}
						}
					}
				}
				aDestPixels = &aBits[aY1*STRIDE + aX1];
				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				int a = aWeight;
				int oma = 256 - a;
				ushort dest = *aDestPixels;
				if (a != 0)
					{
						a >>= 3;
						oma >>= 3;
						uint32 _src = (((color | (color << 16)) & 0x3E07C1F) * a >> 5) & 0x3E07C1F;
						uint32 _dest = (((dest | (dest << 16)) & 0x3E07C1F) * oma >> 5) & 0x3E07C1F;
						*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
					}
			}
		}
		else if (aGMask == 0x7E0)
		{
			const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(ushort);
			if (theColor.mAlpha != 255)
			{
				ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
				ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
				if (dx >= dy)
				{
					uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
							uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
								uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
									uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
									*(aDestPixels+STRIDE) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
							uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
								uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aX0 < STRIDE-1)
						{
							a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
									uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
									*(aDestPixels+aXinc) = (_src | (_src>>16)) + (_dest | (_dest>>16));
								}
							}
						}
					}
				}
				aDestPixels = &aBits[aY1*STRIDE + aX1];
				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
				int oma = 256 - a;
				ushort dest = *aDestPixels;
				if (a != 0)
					{
						a >>= 3;
						oma >>= 3;
						uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
						uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
						*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
					}
			}
			else
			{
				ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
				ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
				if (dx >= dy)
				{
					uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = aWeight;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
							uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
								uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aY0 < mHeight-1)
						{
							dest = *(aDestPixels+STRIDE);
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
									uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
									*(aDestPixels+STRIDE) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
					ushort dest = *aDestPixels;
					if (a != 0)
						{
							a >>= 3;
							oma >>= 3;
							uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
							uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
							*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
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
								a >>= 3;
								oma >>= 3;
								uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
								uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
								*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
							}
						if (aX0 < STRIDE-1)
						{
							a = aWeight2;
							oma = 256 - a;
							if (a != 0)
							{
								dest = *(aDestPixels+aXinc);
								{
									a >>= 3;
									oma >>= 3;
									uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
									uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
									*(aDestPixels+aXinc) = (_src | (_src>>16)) + (_dest | (_dest>>16));
								}
							}
						}
					}
				}
				aDestPixels = &aBits[aY1*STRIDE + aX1];
				uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
				uchar aWeight2 = (aWeight ^ 0xFF);

				int a = aWeight;
				int oma = 256 - a;
				ushort dest = *aDestPixels;
				if (a != 0)
					{
						a >>= 3;
						oma >>= 3;
						uint32 _src = (((color | (color << 16)) & 0x7E0F81F) * a >> 5) & 0x7E0F81F;
						uint32 _dest = (((dest | (dest << 16)) & 0x7E0F81F) * oma >> 5) & 0x7E0F81F;
						*(aDestPixels) = (_src | (_src>>16)) + (_dest | (_dest>>16));
					}
			}
		}
		else
		{
			if (theColor.mAlpha != 255)
			{
				const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(ushort);

				{
					ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
					ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
					if (dx >= dy)
					{
						uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

						uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
						uchar aWeight2 = (aWeight ^ 0xFF);

						int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
						int oma = 256 - a;
						ushort dest = *aDestPixels;
						if (a != 0)
							*(aDestPixels) =
									((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
									((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
									((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
								*(aDestPixels) =
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
							if (aY0 < mHeight-1)
							{
								dest = *(aDestPixels+STRIDE);
								a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
								oma = 256 - a;
								if (a != 0)
									*(aDestPixels+STRIDE) =
											((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
											((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
											((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
						ushort dest = *aDestPixels;
						if (a != 0)
							*(aDestPixels) =
									((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
									((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
									((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
								*(aDestPixels) =
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
							if (aX0 < STRIDE-1)
							{
								a = ((aWeight2) * (theColor.mAlpha+1)) >> 8;
								oma = 256 - a;
								if (a != 0)
								{
									dest = *(aDestPixels+aXinc);
									*(aDestPixels+aXinc) =
											((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
											((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
											((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
								}
							}
						}
					}
					aDestPixels = &aBits[aY1*STRIDE + aX1];
					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = ((aWeight) * (theColor.mAlpha+1)) >> 8;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						*(aDestPixels) =
								((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
								((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
								((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
				}
			}
			else
			{
				const int STRIDE = mLockedSurfaceDesc.lPitch / sizeof(ushort);

				{
					ushort* aDestPixels = &aBits[aY0*STRIDE + aX0];
					ulong anErrAcc = 0x10000 - (uint32)((1.0f - fabsf((float)(theStartX - aX0))) * (1.0f - fabsf((float)(theStartY - aY0))) * 65536.0f);
					if (dx >= dy)
					{
						uint32 anErrAdj = (uint32)(dyd / dxd * 0x10000);

						uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
						uchar aWeight2 = (aWeight ^ 0xFF);

						int a = aWeight;
						int oma = 256 - a;
						ushort dest = *aDestPixels;
						if (a != 0)
							*(aDestPixels) =
									((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
									((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
									((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
								*(aDestPixels) =
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
							if (aY0 < mHeight-1)
							{
								dest = *(aDestPixels+STRIDE);
								a = aWeight2;
								oma = 256 - a;
								if (a != 0)
									*(aDestPixels+STRIDE) =
											((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
											((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
											((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
						ushort dest = *aDestPixels;
						if (a != 0)
							*(aDestPixels) =
									((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
									((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
									((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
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
								*(aDestPixels) =
										((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
										((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
										((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
							if (aX0 < STRIDE-1)
							{
								a = aWeight2;
								oma = 256 - a;
								if (a != 0)
								{
									dest = *(aDestPixels+aXinc);
									*(aDestPixels+aXinc) =
											((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
											((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
											((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
								}
							}
						}
					}
					aDestPixels = &aBits[aY1*STRIDE + aX1];
					uchar aWeight = 255 - (uchar)(anErrAcc >> 8);
					uchar aWeight2 = (aWeight ^ 0xFF);

					int a = aWeight;
					int oma = 256 - a;
					ushort dest = *aDestPixels;
					if (a != 0)
						*(aDestPixels) =
								((((color & aRMask) * a + (dest & aRMask) * oma) >> 8) & aRMask) |
								((((color & aGMask) * a + (dest & aGMask) * oma) >> 8) & aGMask) |
								((((color & aBMask) * a + (dest & aBMask) * oma) >> 8) & aBMask);
				}
			}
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

void DeviceImage::FillScanLinesWithCoverage(RenderDevice::Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode, const uint8* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight)
{
	if (theSpanCount == 0)
		return;

	if (mNoLock)
		return;

	if (!LockSurface())
		return;

	uint32 aRMask = mLockedSurfaceDesc.ddpfPixelFormat.dwRBitMask;
	uint32 aGMask = mLockedSurfaceDesc.ddpfPixelFormat.dwGBitMask;
	uint32 aBMask = mLockedSurfaceDesc.ddpfPixelFormat.dwBBitMask;

	if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
	{
		ushort src =
			(((theColor.mRed * aRMask) >> 8) & aRMask) |
			(((theColor.mGreen * aGMask) >> 8) & aGMask) |
			(((theColor.mBlue * aBMask) >> 8) & aBMask);
		ushort* theBits = (ushort*)mLockedSurfaceDesc.lpSurface;

		for (int i = 0; i < theSpanCount; ++i)
		{
			RenderDevice::Span* aSpan = &theSpans[i];
			int x = aSpan->mX - theCoverX;
			int y = aSpan->mY - theCoverY;

			ushort* aDestPixels = &theBits[aSpan->mY*mWidth + aSpan->mX];
			const uint8* aCoverBits = &theCoverage[y*theCoverWidth+x];
			for (int w = 0; w < aSpan->mWidth; ++w)
			{
				int cover = *aCoverBits++;
				int a = ((cover+1) * theColor.mAlpha) >> 8;
				int oma = 256 - a;
				ushort dest = *aDestPixels;

				*(aDestPixels++) =
					((((dest & aRMask) * oma + (src & aRMask) * a) >> 8) & aRMask) |
					((((dest & aGMask) * oma + (src & aGMask) * a) >> 8) & aGMask) |
					((((dest & aBMask) * oma + (src & aBMask) * a) >> 8) & aBMask);
			}
		}
	}
	else if (mLockedSurfaceDesc.ddpfPixelFormat.dwRGBBitCount == 32)
	{
		uint32 src =
			(((theColor.mRed * aRMask) >> 8) & aRMask) |
			(((theColor.mGreen * aGMask) >> 8) & aGMask) |
			(((theColor.mBlue * aBMask) >> 8) & aBMask);
		uint32* theBits = (uint32*)mLockedSurfaceDesc.lpSurface;

		for (int i = 0; i < theSpanCount; ++i)
		{
			RenderDevice::Span* aSpan = &theSpans[i];
			int x = aSpan->mX - theCoverX;
			int y = aSpan->mY - theCoverY;

			uint32* aDestPixels = &theBits[aSpan->mY*mWidth + aSpan->mX];
			const uint8* aCoverBits = &theCoverage[y*theCoverWidth+x];
			for (int w = 0; w < aSpan->mWidth; ++w)
			{
				int cover = *aCoverBits++;
				int a = ((cover+1) * theColor.mAlpha) >> 8;
				int oma = 256 - a;
				uint32 dest = *aDestPixels;

				*(aDestPixels++) =
					((((dest & aRMask) * oma + (src & aRMask) * a) >> 8) & aRMask) |
					((((dest & aGMask) * oma + (src & aGMask) * a) >> 8) & aGMask) |
					((((dest & aBMask) * oma + (src & aBMask) * a) >> 8) & aBMask);
			}
		}
	}

	UnlockSurface();
	DeleteAllNonSurfaceData();
}

bool DeviceImage::CheckCache(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.CheckData(theSrcFile, theAltData == "*" ? theAltData : "DDImage5:" + theAltData);
}

DeviceImage* DeviceImage::ReadFromCache(const std::string& theSrcFile, const std::string& theAltData)
{
	void* thePtr = NULL;
	int theSize;
	if (!gSexyCache.GetData(theSrcFile, "DDImage5:" + theAltData, &thePtr, &theSize))
		return NULL;

	DeviceImage* anImage = new DeviceImage();
	void* p = thePtr;
	SMemR(&p, &anImage->mWidth, 4);
	SMemR(&p, &anImage->mHeight, 4);
	int aFlags;
	SMemR(&p, &aFlags, 4);
	anImage->ReplaceImageFlags(aFlags >> 16);
	if (aFlags & 1)
	{
		int aSize = anImage->mWidth * anImage->mHeight;
		anImage->mColorTable = new uint32[256];
		anImage->mColorIndices = new uchar[aSize];
		SMemR(&p, anImage->mColorTable, 1024);
		SMemR(&p, anImage->mColorIndices, aSize);
	}
	else
	{
		int aSize = anImage->mWidth * anImage->mHeight;
		anImage->mBits = new uint32[aSize + 1];
		anImage->mBits[aSize] = MEMORYCHECK_ID;
		SMemR(&p, anImage->mBits, aSize * 4);
	}
	SMemR(&p, &anImage->mNumCols, 4);
	SMemR(&p, &anImage->mNumRows, 4);
	SMemR(&p, &anImage->mForcedMode, 1);
	SMemR(&p, &anImage->mHasTrans, 1);
	SMemR(&p, &anImage->mHasAlpha, 1);
	SMemR(&p, &anImage->mIsVolatile, 1);
	SMemR(&p, &anImage->mPurgeBits, 1);
	SMemR(&p, &anImage->mWantPal, 1);
	SMemR(&p, &anImage->mBitsChanged, 1);
	SMemR(&p, &anImage->mDither16, 1);

	TriRep* aTriReps[2] = { &anImage->mNormalTriRep, &anImage->mAdditiveTriRep };
	for (int aRepIdx = 0; aRepIdx < 2; aRepIdx++)
	{
		TriRep* aRep = aTriReps[aRepIdx];
		int aLevels;
		SMemR(&p, &aLevels, 4);
		for (int aLevelIdx = 0; aLevelIdx < aLevels; aLevelIdx++)
		{
			aRep->mLevels.push_back(TriRep::Level());
			TriRep::Level* aLevel = &aRep->mLevels.back();
			SMemR(&p, &aLevel->mDetailX, 4);
			SMemR(&p, &aLevel->mDetailY, 4);
			SMemR(&p, &aLevel->mRegionWidth, 4);
			SMemR(&p, &aLevel->mRegionHeight, 4);
			int aNumRegions = aLevel->mRegionWidth * aLevel->mRegionHeight;
			for (int iRegion = 0; iRegion < aNumRegions; iRegion++)
			{
				aLevel->mRegions.push_back(TriRep::Level::Region());
				TriRep::Level::Region* aRegion = &aLevel->mRegions.back();
				SMemR(&p, aRegion, 16);
				int aNumTris;
				SMemR(&p, &aNumTris, 4);
				for (int aTriNum = 0; aTriNum < aNumTris; aTriNum++)
				{
					TriRep::Tri aTri;
					SMemR(&p, &aTri, 24);
					aRegion->mTris.push_back(aTri);
				}
			}
		}
	}
	gSexyCache.FreeGetData(thePtr);

	std::string aSrcPath = theSrcFile;
	if (strncmp(gSexyAppBase->mChangeDirTo.c_str(), aSrcPath.c_str(), gSexyAppBase->mChangeDirTo.length()) == 0)
		aSrcPath.erase(aSrcPath.begin(), aSrcPath.begin() + gSexyAppBase->mChangeDirTo.length());
	if (aSrcPath.length() > 0 && (aSrcPath[0] == '\\' || aSrcPath[0] == '/'))
		aSrcPath.erase(aSrcPath.begin());
	anImage->mFilePath = aSrcPath;
	return anImage;
}

void DeviceImage::WriteToCache(const std::string& theSrcFile, const std::string& theAltData)
{
	if (!gSexyCache.Connected())
		return;

	TriRep* aTriReps[2] = { &mNormalTriRep, &mAdditiveTriRep };
	int aFlags = GetImageFlags() << 16;
	int aSize = 12;
	aSize += mColorTable ? mWidth * mHeight + 1024 : mWidth * mHeight * 4;
	aSize += 16;
	for (int aRepIdx = 0; aRepIdx < 2; aRepIdx++)
	{
		TriRep* aRep = aTriReps[aRepIdx];
		aSize += 4;
		for (int aLevelIdx = 0; aLevelIdx < (int)aRep->mLevels.size(); aLevelIdx++)
		{
			TriRep::Level* aLevel = &aRep->mLevels[aLevelIdx];
			aSize += 16;
			for (int iRegion = 0; iRegion < (int)aLevel->mRegions.size(); iRegion++)
			{
				aSize += 20;
				aSize += 24 * aLevel->mRegions[iRegion].mTris.size();
			}
		}
	}

	void* thePtr = gSexyCache.AllocSetData(theSrcFile, "DDImage5:" + theAltData, aSize);
	if (thePtr == NULL)
		return;

	void* p = thePtr;
	SMemW(&p, &mWidth, 4);
	SMemW(&p, &mHeight, 4);
	uint32* aFlagsPtr = (uint32*)p;
	SMemW(&p, &aFlags, 4);
	if (mColorTable)
	{
		*aFlagsPtr |= 1;
		SMemW(&p, mColorTable, 1024);
		SMemW(&p, mColorIndices, mWidth * mHeight);
	}
	else
	{
		GetBits();
		SMemW(&p, mBits, mWidth * mHeight * 4);
	}
	SMemW(&p, &mNumCols, 4);
	SMemW(&p, &mNumRows, 4);
	SMemW(&p, &mForcedMode, 1);
	SMemW(&p, &mHasTrans, 1);
	SMemW(&p, &mHasAlpha, 1);
	SMemW(&p, &mIsVolatile, 1);
	SMemW(&p, &mPurgeBits, 1);
	SMemW(&p, &mWantPal, 1);
	SMemW(&p, &mBitsChanged, 1);
	SMemW(&p, &mDither16, 1);
	for (int aRepIdx = 0; aRepIdx < 2; aRepIdx++)
	{
		TriRep* aRep = aTriReps[aRepIdx];
		int aLevels = aRep->mLevels.size();
		SMemW(&p, &aLevels, 4);
		for (int aLevelIdx = 0; aLevelIdx < (int)aRep->mLevels.size(); aLevelIdx++)
		{
			TriRep::Level* aLevel = &aRep->mLevels[aLevelIdx];
			SMemW(&p, &aLevel->mDetailX, 4);
			SMemW(&p, &aLevel->mDetailY, 4);
			SMemW(&p, &aLevel->mRegionWidth, 4);
			SMemW(&p, &aLevel->mRegionHeight, 4);
			int aNumRegions = aLevel->mRegionWidth * aLevel->mRegionHeight;
			for (int iRegion = 0; iRegion < aNumRegions; iRegion++)
			{
				TriRep::Level::Region* aRegion = &aLevel->mRegions[iRegion];
				SMemW(&p, aRegion, 16);
				int aNumTris = aRegion->mTris.size();
				SMemW(&p, &aNumTris, 4);
				for (int aTriNum = 0; aTriNum < aNumTris; aTriNum++)
					SMemW(&p, &aRegion->mTris[aTriNum], 24);
			}
		}
	}
	gSexyCache.SetData(thePtr);
	gSexyCache.FreeSetData(thePtr);

	int aLastDotPos = theSrcFile.rfind('.');
	if (aLastDotPos != -1)
		gSexyCache.SetFileDeps(theSrcFile, "DDImage5:" + theAltData, theSrcFile);
	else
	{
		int aLastSlashPos = std::max((int)theSrcFile.rfind('\\'), (int)theSrcFile.rfind('/'));
		gSexyCache.SetFileDeps(theSrcFile, "DDImage5:" + theAltData, theSrcFile + ".*\n" + theSrcFile + "_.*\n" + theSrcFile.substr(0, aLastSlashPos + 1) + "_" + theSrcFile.substr(aLastSlashPos + 1, theSrcFile.length() - aLastSlashPos - 1) + ".*");
	}
}

bool DeviceImage::SetCacheUpToDate(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.SetUpToDate(theSrcFile, theAltData == "*" ? theAltData : "DDImage5:" + theAltData);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(DeviceImage);
