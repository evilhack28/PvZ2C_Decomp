//
//  Graphics.cpp
//
//  SexyAppFramework, PvZ2C (arm64-v8a, 3.5.7).
//  Sexy::Graphics + Sexy::GraphicsState.
//  Reconstructed by EvilHack28 on 2026-09-07.
//

#include "Graphics.h"
#include "RenderDevice.h"
#include "MemoryImage.h"
#include "SexyAppBase.h"
#include "IGraphicsDriver.h"

using namespace Sexy;

/////////////// NullRenderDevice ///////////////

namespace Sexy
{

class NullRenderDevice : public RenderDevice
{
public:
	virtual RenderDevice3D* Get3D() { return NULL; }
	virtual bool CanFillPoly() { return false; }
	virtual HRenderContext CreateContext(Image* theDestImage, const HRenderContext& theSourceContext) { return HRenderContext(1); }
	virtual void DeleteContext(const HRenderContext& theContext) {}
	virtual void SetCurrentContext(const HRenderContext& theContext) {}
	virtual HRenderContext GetCurrentContext() const { return HRenderContext(1); }
	virtual void PushState() {}
	virtual void PopState() {}
	virtual void ClearRect(const Rect& theRect) {}
	virtual void FillRect(const Rect& theRect, const Color& theColor, int theDrawMode) {}
	virtual void FillScanLinesWithCoverage(Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode, const uint8* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) {}
	virtual void FillPoly(const Point theVertices[], int theNumVertices, const Rect* theClipRect, const Color& theColor, int theDrawMode, int tx, int ty) {}
	virtual void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode, bool antiAlias) {}
	virtual void Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode) {}
	virtual void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode) {}
	virtual void BltRotated(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) {}
	virtual void BltMatrix(Image* theImage, float x, float y, const SexyMatrix3& theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect, bool blend) {}
	virtual void BltMatrix2(Image* theImage, float x, float y, const SexyMatrix3& theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect& theSrcRect, bool blend, bool center) {}
	virtual void BltTriangles(Image* theImage, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, const Rect* theClipRect) {}
	virtual void BltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode) {}
	virtual void BltStretched(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch, bool mirror) {}
	virtual void CopyIntoImage(Image* theTexture, int offsetX, int offsetY, int widthX, int widthY, void* sourceTextureData) {}
	virtual void BltStretchedAndRotated(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY, bool fastStretch, bool mirror) {}
};

}

/////////////// GraphicsState ///////////////

void GraphicsState::CopyStateFrom(const GraphicsState* theState)
{
	mDestImage = theState->mDestImage;
	mTransX = theState->mTransX;
	mTransY = theState->mTransY;
	mClipRect = theState->mClipRect;
	mFont = theState->mFont;
	mPushedColorVector = theState->mPushedColorVector;
	mColor = theState->mColor;
	mFinalColor = theState->mFinalColor;
	mDrawMode = theState->mDrawMode;
	mColorizeImages = theState->mColorizeImages;
	mFastStretch = theState->mFastStretch;
	mWriteColoredString = theState->mWriteColoredString;
	mLinearBlend = theState->mLinearBlend;
	mIs3D = theState->mIs3D;
	mScaleX = theState->mScaleX;
	mScaleY = theState->mScaleY;
	mScaleOrigX = theState->mScaleOrigX;
	mScaleOrigY = theState->mScaleOrigY;
}

/////////////// Graphics ctors / dtor ///////////////

Graphics::Graphics(Image* theDestImage)
	: mStateStack(PooledAllocator<GraphicsState, SimpleMemPool>(&msGraphicsStatePoolAllocator))
{
	mFont = NULL;
	mDestImage = theDestImage;
	mDrawMode = 0;
	mColorizeImages = false;
	mFastStretch = false;
	mWriteColoredString = true;
	mLinearBlend = false;
	mRenderDevice = NULL;
	mGraphics3D = NULL;
	mTransX = 0;
	mTransY = 0;
	mScaleX = 1;
	mScaleY = 1;
	mScaleOrigX = 0;
	mScaleOrigY = 0;

	if (theDestImage != NULL)
	{
		mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
		InitRenderInfo(NULL);
	}
}

Graphics::Graphics(const Graphics& theGraphics)
	: mStateStack(PooledAllocator<GraphicsState, SimpleMemPool>(&msGraphicsStatePoolAllocator))
{
	CopyStateFrom(&theGraphics);
	InitRenderInfo(&theGraphics);
}

Graphics::~Graphics()
{
	if (mGraphics3D != NULL)
		delete mGraphics3D;

	if (mRenderDevice != NULL)
		mRenderDevice->DeleteContext(mRenderContext);
}

void Graphics::InitRenderInfo(const Graphics* theSourceGraphics)
{
	static NullRenderDevice sNullRenderDevice;

	mGraphics3D = NULL;
	mIs3D = false;

	RenderDevice3D* aHardwareDevice3D = gSexyAppBase->mGraphicsDriver->GetRenderDevice3D();
	if (aHardwareDevice3D != NULL)
	{
		HRenderContext aContext;
		if (theSourceGraphics != NULL)
			aContext = aHardwareDevice3D->CreateContext(mDestImage, theSourceGraphics->mRenderContext);
		else
			aContext = aHardwareDevice3D->CreateContext(mDestImage);

		if (aContext.IsValid())
		{
			mRenderDevice = aHardwareDevice3D;
			mRenderContext = aContext;
			mGraphics3D = new Graphics3D(this, aHardwareDevice3D, mRenderContext);
			mIs3D = true;
		}
	}

	if (!mRenderContext.IsValid())
	{
		RenderDevice* aHardwareDevice = gSexyAppBase->mGraphicsDriver->GetRenderDevice();
		if (aHardwareDevice != NULL)
		{
			HRenderContext aContext;
			if (theSourceGraphics != NULL)
				aContext = aHardwareDevice->CreateContext(mDestImage, theSourceGraphics->mRenderContext);
			else
				aContext = aHardwareDevice->CreateContext(mDestImage);

			if (aContext.IsValid())
			{
				mRenderDevice = aHardwareDevice;
				mRenderContext = aContext;
				mGraphics3D = NULL;
				mIs3D = true;
			}
		}
	}

	if (!mRenderContext.IsValid())
	{
		MemoryImage* aMemoryImage = mDestImage != NULL ? mDestImage->AsMemoryImage() : NULL;
		if (aMemoryImage != NULL)
			mRenderDevice = aMemoryImage;
		else
			mRenderDevice = &sNullRenderDevice;

		mRenderContext = mRenderDevice->CreateContext(mDestImage);

		if (mGraphics3D != NULL)
		{
			delete mGraphics3D;
			mGraphics3D = NULL;
		}

		mIs3D = false;
	}
}

/////////////// small accessors ///////////////

void Graphics::SetFont(Font* theFont) { mFont = theFont; }
Font* Graphics::GetFont() { return mFont; }
const Color& Graphics::GetColor() { return mColor; }
Graphics3D* Graphics::Get3D() { return mGraphics3D; }
void Graphics::SetDrawMode(int theDrawMode) { mDrawMode = theDrawMode; }
int Graphics::GetDrawMode() { return mDrawMode; }
void Graphics::SetColorizeImages(bool colorizeImages) { mColorizeImages = colorizeImages; }
bool Graphics::GetColorizeImages() { return mColorizeImages; }
void Graphics::SetFastStretch(bool fastStretch) { mFastStretch = fastStretch; }
bool Graphics::GetFastStretch() { return mFastStretch; }
void Graphics::SetLinearBlend(bool linear) { mLinearBlend = linear; }
bool Graphics::GetLinearBlend() { return mLinearBlend; }

/////////////// color ///////////////

void Graphics::SetColor(const Color& theColor)
{
	mColor = theColor;
	CalcFinalColor();
}

void Graphics::PushColorMult()
{
	mPushedColorVector.push_back(mFinalColor);
	CalcFinalColor();
}

void Graphics::PopColorMult()
{
	mPushedColorVector.pop_back();
	CalcFinalColor();
}

inline const Color& Graphics::GetFinalColor()
{
	if (mPushedColorVector.size() > 0)
		return mFinalColor;
	else
		return mColor;
}

void Graphics::CalcFinalColor()
{
	if (mPushedColorVector.size() == 0)
	{
		mFinalColor = mColor;
	}
	else
	{
		const Color& aMult = mPushedColorVector.back();
		mFinalColor = Color(
			std::min(255, aMult.mRed * mColor.mRed / 255),
			std::min(255, aMult.mGreen * mColor.mGreen / 255),
			std::min(255, aMult.mBlue * mColor.mBlue / 255),
			std::min(255, aMult.mAlpha * mColor.mAlpha / 255));
	}
}

/////////////// transform ///////////////

void Graphics::Translate(int theTransX, int theTransY)
{
	mTransX += theTransX;
	mTransY += theTransY;
}

void Graphics::TranslateF(float theTransX, float theTransY)
{
	mTransX += theTransX;
	mTransY += theTransY;
}

void Graphics::SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY)
{
	mScaleX = theScaleX;
	mScaleY = theScaleY;
	mScaleOrigX = theOrigX;
	mScaleOrigY = theOrigY;
	mScaleOrigX += mTransX;
	mScaleOrigY += mTransY;
}

/////////////// clip ///////////////

void Graphics::SetClipRect(const Rect& theRect)
{
	SetClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::SetClipRect(int theX, int theY, int theWidth, int theHeight)
{
	Rect aClipRect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
	mClipRect = aClipRect.Intersection(Rect((int)mTransX + theX, (int)mTransY + theY, theWidth, theHeight));
}

void Graphics::ClipRect(const Rect& theRect)
{
	ClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::ClipRect(int theX, int theY, int theWidth, int theHeight)
{
	mClipRect = mClipRect.Intersection(Rect((int)mTransX + theX, (int)mTransY + theY, theWidth, theHeight));
}

void Graphics::ClearClipRect()
{
	mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
}

/////////////// rect forwarders ///////////////

void Graphics::ClearRect(const Rect& theRect)
{
	ClearRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::ClearRect(int theX, int theY, int theWidth, int theHeight)
{
	SetAsCurrentContext();
	Rect aRect = Rect((int)mTransX + theX, (int)mTransY + theY, theWidth, theHeight).Intersection(mClipRect);
	mRenderDevice->ClearRect(aRect);
}

void Graphics::FillRect(const Rect& theRect)
{
	FillRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::DrawRect(const Rect& theRect)
{
	DrawRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::FillRect(int theX, int theY, int theWidth, int theHeight)
{
	const Color& aColor = GetFinalColor();
	if (aColor.mAlpha == 0)
		return;

	SetAsCurrentContext();
	Rect aRect = Rect((int)mTransX + theX, (int)mTransY + theY, theWidth, theHeight).Intersection(mClipRect);
	mRenderDevice->FillRect(aRect, aColor, mDrawMode);
}

void Graphics::DrawRect(int theX, int theY, int theWidth, int theHeight)
{
	const Color& aColor = GetFinalColor();
	if (aColor.mAlpha == 0)
		return;

	Rect aDestRect((int)mTransX + theX, (int)mTransY + theY, theWidth, theHeight);
	Rect aFullDestRect((int)mTransX + theX, (int)mTransY + theY, theWidth + 1, theHeight + 1);
	Rect aFullClippedRect = aFullDestRect.Intersection(mClipRect);

	if (aFullDestRect == aFullClippedRect)
	{
		SetAsCurrentContext();
		mRenderDevice->DrawRect(aDestRect, aColor, mDrawMode);
	}
	else
	{
		FillRect(theX, theY, theWidth + 1, 1);
		FillRect(theX, theY + theHeight, theWidth + 1, 1);
		FillRect(theX, theY + 1, 1, theHeight - 1);
		FillRect(theX + theWidth, theY + 1, 1, theHeight - 1);
	}
}

const Color& Graphics::GetImageColor()
{
	if (mPushedColorVector.size() != 0)
	{
		if (mColorizeImages)
			return mFinalColor;

		return mPushedColorVector.back();
	}

	if (mColorizeImages)
		return mColor;

	return mDefaultImageColor;
}

/////////////// image forwarders ///////////////

void Graphics::DrawImageBox(const Rect& theDest, Image* theComponentImage)
{
	DrawImageBox(Rect(0, 0, theComponentImage->mWidth, theComponentImage->mHeight), theDest, theComponentImage);
}

void Graphics::DrawImageBoxStretch(const Rect& theDest, Image* theComponentImage)
{
	DrawImageBoxStretch(Rect(0, 0, theComponentImage->mWidth, theComponentImage->mHeight), theDest, theComponentImage);
}

void Graphics::DrawImageCel(Image* theImageStrip, int theX, int theY, int theCel)
{
	DrawImageCel(theImageStrip, theX, theY, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCel)
{
	DrawImageCel(theImageStrip, theDestRect, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image* theImageStrip, int theX, int theY, int theCelCol, int theCelRow)
{
	if (theCelRow < 0 || theCelCol < 0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols)
		return;

	int aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
	int aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
	Rect aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);

	DrawImage(theImageStrip, theX, theY, aSrcRect);
}

void Graphics::DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCelCol, int theCelRow)
{
	if (theCelRow < 0 || theCelCol < 0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols)
		return;

	int aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
	int aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
	Rect aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);

	DrawImage(theImageStrip, theDestRect, aSrcRect);
}

void Graphics::DrawImageTransformHelper(Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float x, float y, bool useFloat)
{
	if (theTransform.mComplex || (Get3D() && useFloat))
	{
		DrawImageMatrix(theImage, theTransform.GetMatrix(), theSrcRect, x, y);
		return;
	}

	// Translate into appropriate graphics call
	float w2 = theSrcRect.mWidth / 2.0f;
	float h2 = theSrcRect.mHeight / 2.0f;

	if (theTransform.mHaveRot)
	{
		float rx = w2 - theTransform.mTransX1;
		float ry = h2 - theTransform.mTransY1;

		x = x + theTransform.mTransX2 - rx + 0.5f;
		y = y + theTransform.mTransY2 - ry + 0.5f;

		if (useFloat)
			DrawImageRotatedF(theImage, x, y, theTransform.mRot, rx, ry, &theSrcRect);
		else
			DrawImageRotated(theImage, (int)x, (int)y, theTransform.mRot, (int)rx, (int)ry, &theSrcRect);
	}
	else if (theTransform.mHaveScale)
	{
		bool mirror = false;
		if (theTransform.mScaleX == -1)
		{
			if (theTransform.mScaleY == 1)
			{
				x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
				y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;
				DrawImageMirror(theImage, (int)x, (int)y, theSrcRect);
				return;
			}
			mirror = true;
		}

		float sw = w2 * theTransform.mScaleX;
		float sh = h2 * theTransform.mScaleY;

		x = x + theTransform.mTransX2 - sw;
		y = y + theTransform.mTransY2 - sh;

		Rect aDestRect((int)x, (int)y, (int)(sw * 2), (int)(sh * 2));
		DrawImageMirror(theImage, aDestRect, theSrcRect, mirror);
	}
	else
	{
		x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
		y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;

		if (useFloat)
			DrawImageF(theImage, x, y, theSrcRect);
		else
			DrawImage(theImage, (int)x, (int)y, theSrcRect);
	}
}

void Graphics::DrawImageTransform(Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float x, float y)
{
	DrawImageTransformHelper(theImage, theTransform, theSrcRect, x, y, false);
}

void Graphics::DrawImageTransformF(Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float x, float y)
{
	DrawImageTransformHelper(theImage, theTransform, theSrcRect, x, y, true);
}

void Graphics::DrawImageTransform(Image* theImage, const Transform& theTransform, float x, float y)
{
	DrawImageTransformHelper(theImage, theTransform, Rect(0, 0, theImage->mWidth, theImage->mHeight), x, y, false);
}

void Graphics::DrawImageTransformF(Image* theImage, const Transform& theTransform, float x, float y)
{
	DrawImageTransformHelper(theImage, theTransform, Rect(0, 0, theImage->mWidth, theImage->mHeight), x, y, true);
}

void Graphics::DrawImageRotated(Image* theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect* theSrcRect)
{
	DrawImageRotatedF(theImage, (float)theX, (float)theY, theRot, (float)theRotCenterX, (float)theRotCenterY, theSrcRect);
}

void Graphics::DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, const Rect* theSrcRect)
{
	if (theSrcRect == NULL)
		DrawImageRotatedF(theImage, theX, theY, theRot, theImage->GetWidth() / 2.0f, theImage->GetHeight() / 2.0f, theSrcRect);
	else
		DrawImageRotatedF(theImage, theX, theY, theRot, theSrcRect->mWidth / 2.0f, theSrcRect->mHeight / 2.0f, theSrcRect);
}

void Graphics::DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, float theRotCenterX, float theRotCenterY, const Rect* theSrcRect)
{
	theX += mTransX;
	theY += mTransY;

	SetAsCurrentContext();
	if (theSrcRect == NULL)
	{
		Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
		mRenderDevice->BltRotated(theImage, theX, theY, aSrcRect, mClipRect, GetImageColor(), mDrawMode, theRot, theRotCenterX, theRotCenterY);
	}
	else
		mRenderDevice->BltRotated(theImage, theX, theY, *theSrcRect, mClipRect, GetImageColor(), mDrawMode, theRot, theRotCenterX, theRotCenterY);
}

void Graphics::DrawImageRotated(Image* theImage, int theX, int theY, double theRot, const Rect* theSrcRect)
{
	if (theSrcRect != NULL)
		DrawImageRotatedF(theImage, (float)theX, (float)theY, theRot, (float)(theSrcRect->mWidth / 2), (float)(theSrcRect->mHeight / 2), theSrcRect);
	else
		DrawImageRotatedF(theImage, (float)theX, (float)theY, theRot, (float)(theImage->GetWidth() / 2), (float)(theImage->GetHeight() / 2), NULL);
}

void Graphics::DrawImageRotatedAndStretched(Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight, double theRot, float theRotCenterX, float theRotCenterY, const Rect* theSrcRect)
{
	Rect aDestRect((int)mTransX + theX, (int)mTransY + theY, theStretchedWidth, theStretchedHeight);
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);

	SetAsCurrentContext();
	mRenderDevice->BltStretchedAndRotated(theImage, aDestRect, aSrcRect, mClipRect, GetImageColor(), mDrawMode, theRot, theRotCenterX, theRotCenterY, mFastStretch, false);
}

void Graphics::DrawImageMirror(Image* theImage, int theX, int theY, bool mirror)
{
	DrawImageMirror(theImage, theX, theY, Rect(0, 0, theImage->mWidth, theImage->mHeight), mirror);
}

void Graphics::DrawImageMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, bool mirror)
{
	if (!mirror)
	{
		DrawImage(theImage, theX, theY, theSrcRect);
		return;
	}

	theX += (int)mTransX;
	theY += (int)mTransY;

	if ((theSrcRect.mX + theSrcRect.mWidth > theImage->GetWidth()) ||
		(theSrcRect.mY + theSrcRect.mHeight > theImage->GetHeight()))
		return;

	Rect aDestRect = Rect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);

	int aTotalClip = theSrcRect.mWidth - aDestRect.mWidth;
	int aLeftClip = aDestRect.mX - theX;
	int aRightClip = aTotalClip - aLeftClip;

	Rect aSrcRect(theSrcRect.mX + aRightClip, theSrcRect.mY + aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

	if ((aSrcRect.mWidth > 0) && (aSrcRect.mHeight > 0))
	{
		SetAsCurrentContext();
		mRenderDevice->BltMirror(theImage, aDestRect.mX, aDestRect.mY, aSrcRect, GetImageColor(), mDrawMode);
	}
}

void Graphics::DrawImageMirror(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, bool mirror)
{
	if (!mirror)
	{
		DrawImage(theImage, theDestRect, theSrcRect);
		return;
	}

	Rect aDestRect((int)mTransX + theDestRect.mX, (int)mTransY + theDestRect.mY, theDestRect.mWidth, theDestRect.mHeight);

	SetAsCurrentContext();
	mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, true);
}

void Graphics::DrawImage(Image* theImage, int theX, int theY)
{
	if (mScaleX != 1.0f || mScaleY != 1.0f)
	{
		DrawImage(theImage, theX, theY, Rect(0, 0, theImage->mWidth, theImage->mHeight));
		return;
	}

	int aX = (int)mTransX + theX;
	int aY = (int)mTransY + theY;

	Rect aClippedRect = Rect(aX, aY, theImage->GetWidth(), theImage->GetHeight()).Intersection(mClipRect);
	Rect aSrcRect(aClippedRect.mX - aX, aClippedRect.mY - aY, aClippedRect.mWidth, aClippedRect.mHeight);

	if (aSrcRect.mWidth > 0 && aSrcRect.mHeight > 0)
	{
		SetAsCurrentContext();
		mRenderDevice->Blt(theImage, aClippedRect.mX, aClippedRect.mY, aSrcRect, GetImageColor(), mDrawMode);
	}
}

void Graphics::DrawImage(Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight)
{
	Rect aDestRect((int)mTransX + theX, (int)mTransY + theY, theStretchedWidth, theStretchedHeight);
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);

	SetAsCurrentContext();
	mRenderDevice->BltStretched(theImage, aDestRect, aSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, false);
}

void Graphics::DrawImage(Image* theImage, int theX, int theY, const Rect& theSrcRect)
{
	if (theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth() &&
		theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight())
	{
		int aX = (int)mTransX + theX;
		int aY = (int)mTransY + theY;

		if (mScaleX == 1.0f && mScaleY == 1.0f)
		{
			Rect aClippedRect = Rect(aX, aY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);
			Rect aSrcRect(theSrcRect.mX + aClippedRect.mX - aX, theSrcRect.mY + aClippedRect.mY - aY, aClippedRect.mWidth, aClippedRect.mHeight);

			if (aSrcRect.mWidth > 0 && aSrcRect.mHeight > 0)
			{
				SetAsCurrentContext();
				mRenderDevice->Blt(theImage, aClippedRect.mX, aClippedRect.mY, aSrcRect, GetImageColor(), mDrawMode);
			}
		}
		else
		{
			Rect aDestRect(
				(int)(floor(((float)aX - mScaleOrigX) * mScaleX) + mScaleOrigX),
				(int)(floor(mScaleY * ((float)aY - mScaleOrigY)) + mScaleOrigY),
				(int)ceilf((float)theSrcRect.mWidth * mScaleX),
				(int)ceilf(mScaleY * (float)theSrcRect.mHeight));

			SetAsCurrentContext();
			mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, false);
		}
	}
}

void Graphics::DrawImage(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect)
{
	Rect aDestRect((int)mTransX + theDestRect.mX, (int)mTransY + theDestRect.mY, theDestRect.mWidth, theDestRect.mHeight);

	if (mScaleX != 1.0f || mScaleY != 1.0f)
	{
		aDestRect = Rect(
			(int)(floor(((float)aDestRect.mX - mScaleOrigX) * mScaleX) + mScaleOrigX),
			(int)(floor(mScaleY * ((float)aDestRect.mY - mScaleOrigY)) + mScaleOrigY),
			(int)ceilf((float)aDestRect.mWidth * mScaleX),
			(int)ceilf(mScaleY * (float)aDestRect.mHeight));
	}

	SetAsCurrentContext();
	mRenderDevice->BltStretched(theImage, aDestRect, theSrcRect, mClipRect, GetImageColor(), mDrawMode, mFastStretch, false);
}

void Graphics::CopyIntoImage(Image* theTexture, int offsetX, int offsetY, int widthX, int widthY, void* sourceTextureData)
{
	mRenderDevice->CopyIntoImage(theTexture, offsetX, offsetY, widthX, widthY, sourceTextureData);
}

void Graphics::DrawImageF(Image* theImage, float theX, float theY, const Rect& theSrcRect)
{
	float aX = theX + mTransX;
	float aY = theY + mTransY;

	SetAsCurrentContext();
	mRenderDevice->BltF(theImage, aX, aY, theSrcRect, mClipRect, GetImageColor(), mDrawMode);
}

void Graphics::DrawImageF(Image* theImage, float theX, float theY)
{
	float aX = theX + mTransX;
	float aY = theY + mTransY;
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);

	SetAsCurrentContext();
	mRenderDevice->BltF(theImage, aX, aY, aSrcRect, mClipRect, GetImageColor(), mDrawMode);
}

void Graphics::DrawImageMatrix2(Image* theImage, const SexyMatrix3& theMatrix, const Rect& theSrcRect, const Color& color)
{
	SetAsCurrentContext();
	mRenderDevice->BltMatrix2(theImage, mTransX, mTransY, theMatrix, mClipRect, color, mDrawMode, theSrcRect, mLinearBlend, false);
}

void Graphics::DrawImageMatrix2(Image* theImage, const SexyMatrix3& theMatrix, const Rect& theSrcRect)
{
	SetAsCurrentContext();
	mRenderDevice->BltMatrix2(theImage, mTransX, mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, theSrcRect, mLinearBlend, false);
}

void Graphics::DrawImageMatrix2(Image* theImage, const SexyMatrix3& theMatrix)
{
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
	SetAsCurrentContext();
	mRenderDevice->BltMatrix2(theImage, mTransX, mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, aSrcRect, mLinearBlend, false);
}

void Graphics::DrawImageMatrix(Image* theImage, const SexyMatrix3& theMatrix, const Rect& theSrcRect, float x, float y)
{
	SetAsCurrentContext();
	mRenderDevice->BltMatrix(theImage, x + mTransX, y + mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, theSrcRect, mLinearBlend);
}

void Graphics::DrawImageMatrix(Image* theImage, const SexyMatrix3& theMatrix, float x, float y)
{
	Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
	SetAsCurrentContext();
	mRenderDevice->BltMatrix(theImage, x + mTransX, y + mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, aSrcRect, mLinearBlend);
}

void Graphics::DrawImageMatrixOptimized(Image* theImage, const SexyMatrix3& theMatrix, bool bNeedUpdateImage)
{
	SetAsCurrentContext();
	mRenderDevice->BltMatrixOptimized(theImage, mTransX, mTransY, theMatrix, mClipRect, GetImageColor(), mDrawMode, mLinearBlend, bNeedUpdateImage);
}

/////////////// polygon fill comparators ///////////////

int Graphics::PFCompareInd(const void* u, const void* v)
{
	return mPFPoints[*(const int*)u].mY <= mPFPoints[*(const int*)v].mY ? -1 : 1;
}

int Graphics::PFCompareActive(const void* u, const void* v)
{
	return ((const Edge*)u)->mX <= ((const Edge*)v)->mX ? -1 : 1;
}

/////////////// triangles ///////////////

void Graphics::DrawTriangleTex(Image* theTexture, const TriVertex& v1, const TriVertex& v2, const TriVertex& v3)
{
	TriVertex aVertices[3] = { v1, v2, v3 };

	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, &aVertices, 1, GetImageColor(), mDrawMode, mTransX, mTransY, mLinearBlend, &mClipRect);
}

void Graphics::DrawTrianglesTex(Image* theTexture, const TriVertex theVertices[][3], int theNumTriangles)
{
	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, theVertices, theNumTriangles, GetImageColor(), mDrawMode, mTransX, mTransY, mLinearBlend, &mClipRect);
}

void Graphics::DrawTrianglesTex(Image* theTexture, const TriVertex theVertices[][3], int theNumTriangles, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, const Rect* theClipRect)
{
	SetAsCurrentContext();
	mRenderDevice->BltTriangles(theTexture, theVertices, theNumTriangles, theColor, theDrawMode, tx, ty, blend, theClipRect);
}

void Graphics::DrawTrianglesTexStrip(Image* theTexture, const TriVertex theVertices[], int theNumTriangles)
{
	DrawTrianglesTexStrip(theTexture, theVertices, theNumTriangles, GetImageColor(), mDrawMode, mTransX, mTransY, mLinearBlend);
}

/////////////// lines ///////////////

bool Graphics::DrawLineClipHelper(double* theStartX, double* theStartY, double* theEndX, double* theEndY)
{
	double aStartX = *theStartX;
	double aStartY = *theStartY;
	double aEndX = *theEndX;
	double aEndY = *theEndY;

	// Clip X
	if (aStartX > aEndX)
	{
		std::swap(aStartX, aEndX);
		std::swap(aStartY, aEndY);
	}

	if (aStartX < mClipRect.mX)
	{
		if (aEndX < mClipRect.mX)
			return false;

		double aSlope = (aEndY - aStartY) / (aEndX - aStartX);
		aStartY += (mClipRect.mX - aStartX) * aSlope;
		aStartX = mClipRect.mX;
	}

	if (aEndX >= mClipRect.mX + mClipRect.mWidth)
	{
		if (aStartX >= mClipRect.mX + mClipRect.mWidth)
			return false;

		double aSlope = (aEndY - aStartY) / (aEndX - aStartX);
		aEndY += (mClipRect.mX + mClipRect.mWidth - 1 - aEndX) * aSlope;
		aEndX = mClipRect.mX + mClipRect.mWidth - 1;
	}

	// Clip Y
	if (aStartY > aEndY)
	{
		std::swap(aStartX, aEndX);
		std::swap(aStartY, aEndY);
	}

	if (aStartY < mClipRect.mY)
	{
		if (aEndY < mClipRect.mY)
			return false;

		double aSlope = (aEndX - aStartX) / (aEndY - aStartY);
		aStartX += (mClipRect.mY - aStartY) * aSlope;
		aStartY = mClipRect.mY;
	}

	if (aEndY >= mClipRect.mY + mClipRect.mHeight)
	{
		if (aStartY >= mClipRect.mY + mClipRect.mHeight)
			return false;

		double aSlope = (aEndX - aStartX) / (aEndY - aStartY);
		aEndX += (mClipRect.mY + mClipRect.mHeight - 1 - aEndY) * aSlope;
		aEndY = mClipRect.mY + mClipRect.mHeight - 1;
	}

	*theStartX = aStartX;
	*theStartY = aStartY;
	*theEndX = aEndX;
	*theEndY = aEndY;

	return true;
}

void Graphics::DrawLine(float theStartX, float theStartY, float theEndX, float theEndY)
{
	double aStartX = theStartX + mTransX;
	double aStartY = theStartY + mTransY;
	double aEndX = theEndX + mTransX;
	double aEndY = theEndY + mTransY;

	if (!DrawLineClipHelper(&aStartX, &aStartY, &aEndX, &aEndY))
		return;

	SetAsCurrentContext();
	mRenderDevice->DrawLine(aStartX, aStartY, aEndX, aEndY, GetFinalColor(), mDrawMode);
}

void Graphics::DrawLineAA(float theStartX, float theStartY, float theEndX, float theEndY)
{
	double aStartX = theStartX + mTransX;
	double aStartY = theStartY + mTransY;
	double aEndX = theEndX + mTransX;
	double aEndY = theEndY + mTransY;

	if (!DrawLineClipHelper(&aStartX, &aStartY, &aEndX, &aEndY))
		return;

	SetAsCurrentContext();
	mRenderDevice->DrawLine(aStartX, aStartY, aEndX, aEndY, GetFinalColor(), mDrawMode, true);
}

/////////////// text ///////////////

int Graphics::StringWidth(const SexyString& theString)
{
	return mFont->StringWidth(theString);
}

void Graphics::DrawString(const SexyString& theString, int theX, int theY)
{
	Font* aFont = mFont;
	if (aFont != NULL)
	{
		const Color& aColor = GetFinalColor();
		aFont->DrawString(this, theX, theY, theString, aColor, mClipRect);
	}
}

int Graphics::DrawStringColor(const SexyString& theString, int theX, int theY, int theOldColor)
{
	return WriteString(theString, theX, theY, -1, -1, true, 0, -1, theOldColor);
}

/////////////// state stack ///////////////

void Graphics::SetAsCurrentContext()
{
	mRenderDevice->SetCurrentContext(mRenderContext);
}

void Graphics::PushState()
{
	mStateStack.push_back(GraphicsState());
	mStateStack.back().CopyStateFrom(this);
	SetAsCurrentContext();
	mRenderDevice->PushState();
}

void Graphics::PopState()
{
	if (mStateStack.size() != 0)
	{
		CopyStateFrom(&mStateStack.back());
		mStateStack.pop_back();
	}

	SetAsCurrentContext();
	mRenderDevice->PopState();
}

int Graphics::GetWordWrappedHeight(int theWidth, const SexyString& theLine, int theLineSpacing, int* theMaxWidth, int* theLineCount)
{
	Graphics aGraphics;
	aGraphics.SetFont(mFont);
	return aGraphics.WriteWordWrapped(Rect(0, 0, theWidth, 0), theLine, theLineSpacing, -1, theMaxWidth, -1, NULL, theLineCount);
}

void Graphics::PFInsert(int i, int y)
{
	int j;
	double dx;
	const Point *p, *q;

	j = i < mPFNumVertices - 1 ? i + 1 : 0;
	if (mPFPoints[i].mY < mPFPoints[j].mY)
	{
		p = &mPFPoints[i];
		q = &mPFPoints[j];
	}
	else
	{
		p = &mPFPoints[j];
		q = &mPFPoints[i];
	}
	/* initialize x position at intersection of edge with scanline y */
	mPFActiveEdgeList[mPFNumActiveEdges].mDX = dx = (q->mX - p->mX) / (double)(q->mY - p->mY);
	mPFActiveEdgeList[mPFNumActiveEdges].mX = dx * (y + 0.5 - p->mY - mTransY) + p->mX + mTransX;
	mPFActiveEdgeList[mPFNumActiveEdges].i = i;
	mPFActiveEdgeList[mPFNumActiveEdges].b = p->mY - 1.0 / dx * p->mX;
	mPFNumActiveEdges++;
}

void Graphics::PFDelete(int i)
{
	int j;

	for (j = 0; j < mPFNumActiveEdges && mPFActiveEdgeList[j].i != i; j++);
	if (j >= mPFNumActiveEdges)
		return;	/* edge not in active list; happens at aMinY */

	mPFNumActiveEdges--;
	memcpy(&mPFActiveEdgeList[j], &mPFActiveEdgeList[j + 1], (mPFNumActiveEdges - j) * sizeof(mPFActiveEdgeList[0]));
}

int Graphics::DrawStringWordWrapped(const SexyString& theLine, int theX, int theY, int theWrapWidth, int theLineSpacing, int theJustification, int* theMaxWidth)
{
	int aYOffset = mFont->GetAscent() - mFont->GetAscentPadding();
	return WriteWordWrapped(Rect(theX, theY - aYOffset, theWrapWidth, 0), theLine, theLineSpacing, theJustification, theMaxWidth);
}

/////////////// polygon fill ///////////////

void Graphics::PolyFill(const Point *theVertexList, int theNumVertices, bool convex)
{
	SetAsCurrentContext();
	if (convex && mRenderDevice->CanFillPoly())
	{
		RenderDevice* aDevice = mRenderDevice;
		const Color& aColor = GetFinalColor();
		aDevice->FillPoly(theVertexList, theNumVertices, &mClipRect, aColor, mDrawMode, mTransX, mTransY);
		return;
	}
	//The rest is only in C++
	RenderDevice::Span aSpans[MAX_TEMP_SPANS];
	int aSpanPos = 0;

    int k, y0, y1, y, i, j, xl, xr;
    int *ind;		/* list of vertex indices, sorted by mPFPoints[ind[j]].y */

	int aMinX = mClipRect.mX;
	int aMaxX = mClipRect.mX + mClipRect.mWidth - 1;
	int aMinY = mClipRect.mY;
	int aMaxY = mClipRect.mY + mClipRect.mHeight - 1;

    mPFNumVertices = theNumVertices;
    mPFPoints = theVertexList;

	if (mPFNumVertices<=0) return;

    ind = new int[mPFNumVertices];
    mPFActiveEdgeList = new Edge[mPFNumVertices];

    /* create y-sorted array of indices ind[k] into vertex list */
    for (k=0; k<mPFNumVertices; k++)
		ind[k] = k;
    qsort(ind, mPFNumVertices, sizeof ind[0], PFCompareInd);	/* sort ind by mPFPoints[ind[k]].y */

    mPFNumActiveEdges = 0;				/* start with empty active list */
    k = 0;				/* ind[k] is next vertex to process */
    y0 = max(aMinY, (int)ceil(mPFPoints[ind[0]].mY-0.5 + mTransY));		/* ymin of polygon */
    y1 = min(aMaxY, (int)floor(mPFPoints[ind[mPFNumVertices-1]].mY-0.5 + mTransY));	/* ymax of polygon */

    for (y=y0; y<=y1; y++)
	{
		// step through scanlines
		// scanline y is at y+.5 in continuous coordinates

		// check vertices between previous scanline and current one, if any
		for (; (k < mPFNumVertices) && (mPFPoints[ind[k]].mY + mTransY <= y + 0.5); k++)
		{
			// to simplify, if mPFPoints.mY=y+.5, pretend it's above
			// invariant: y-.5 < mPFPoints[i].mY <= y+.5
			i = ind[k];
			// insert or delete edges before and after vertex i (i-1 to i,
			// and i to i+1) from active list if they cross scanline y

			j = i>0 ? i-1 : mPFNumVertices-1;	// vertex previous to i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(j);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(j, y);

			j = i<mPFNumVertices-1 ? i+1 : 0;	// vertex next after i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(i);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(i, y);
		}

		// sort active edge list by active[j].mX
		qsort(mPFActiveEdgeList, mPFNumActiveEdges, sizeof mPFActiveEdgeList[0], PFCompareActive);

		// draw horizontal segments for scanline y
		for (j = 0; j < mPFNumActiveEdges; j += 2)
		{	// draw horizontal segments
			// span 'tween j & j+1 is inside, span tween j+1 & j+2 is outside
			xl = (int) ceil(mPFActiveEdgeList[j].mX-0.5);		// left end of span
			if (xl<aMinX)
				xl = aMinX;
			xr = (int) floor(mPFActiveEdgeList[j+1].mX-0.5);	// right end of span
			if (xr>aMaxX)
				xr = aMaxX;

			if ((xl <= xr) && (aSpanPos < MAX_TEMP_SPANS))
			{
				RenderDevice::Span* aSpan = &aSpans[aSpanPos++];
				aSpan->mY = y;
				aSpan->mX = xl;
				aSpan->mWidth = xr - xl + 1;
			}

			mPFActiveEdgeList[j].mX += mPFActiveEdgeList[j].mDX;	// increment edge coords
			mPFActiveEdgeList[j+1].mX += mPFActiveEdgeList[j+1].mDX;
		}
	}

	RenderDevice* aDevice = mRenderDevice;
	const Color& aColor = GetFinalColor();
	aDevice->FillScanLines(aSpans, aSpanPos, aColor, mDrawMode);

	delete[] ind;
	delete[] mPFActiveEdgeList;
}

void Graphics::PolyFillAA(const Point *theVertexList, int theNumVertices, bool convex)
{
	SetAsCurrentContext();
	if (convex && mRenderDevice->CanFillPoly())
	{
		RenderDevice* aDevice = mRenderDevice;
		const Color& aColor = GetFinalColor();
		aDevice->FillPoly(theVertexList, theNumVertices, &mClipRect, aColor, mDrawMode, mTransX, mTransY);
		return;
	}

	int i;

	RenderDevice::Span aSpans[MAX_TEMP_SPANS];
	int aSpanPos = 0;

	static uint8 aCoverageBuffer[256*256];
	int aCoverLeft, aCoverRight, aCoverTop, aCoverBottom;

	for (i = 0; i < theNumVertices; ++i)
	{
		const Point* aPt = &theVertexList[i];
		if (i == 0)
		{
			aCoverLeft = aCoverRight = aPt->mX;
			aCoverTop = aCoverBottom = aPt->mY;
		}
		else
		{
			aCoverLeft = min(aCoverLeft, aPt->mX);
			aCoverRight = max(aCoverRight, aPt->mX);
			aCoverTop = min(aCoverTop, aPt->mY);
			aCoverBottom = max(aCoverBottom, aPt->mY);
		}
		aCoverTop -= 5;
		aCoverLeft -= 5;
		aCoverRight += 5;
		aCoverBottom += 5;
	}
	int aCoverWidth = (aCoverRight - aCoverLeft + 1 + 4) & ~3;
	int aCoverHeight = (aCoverBottom - aCoverTop + 1 + 4) & ~3;
	uint8* coverPtr = aCoverageBuffer;
	if (aCoverWidth > 256 || aCoverHeight > 256)
		coverPtr = new uint8[aCoverWidth*aCoverHeight];
	memset(coverPtr, 0, aCoverWidth*aCoverHeight);

    int k, y0, y1, y, j, xl, xr;
    int *ind;		/* list of vertex indices, sorted by mPFPoints[ind[j]].y */

	int aMinX = mClipRect.mX;
	int aMaxX = mClipRect.mX + mClipRect.mWidth - 1;
	int aMinY = mClipRect.mY;
	int aMaxY = mClipRect.mY + mClipRect.mHeight - 1;

    mPFNumVertices = theNumVertices;
    mPFPoints = theVertexList;

	if (mPFNumVertices<=0) return;

    ind = new int[mPFNumVertices];
    mPFActiveEdgeList = new Edge[mPFNumVertices];

    /* create y-sorted array of indices ind[k] into vertex list */
    for (k=0; k<mPFNumVertices; k++)
		ind[k] = k;
    qsort(ind, mPFNumVertices, sizeof ind[0], PFCompareInd);	/* sort ind by mPFPoints[ind[k]].y */

    mPFNumActiveEdges = 0;				/* start with empty active list */
    k = 0;				/* ind[k] is next vertex to process */
    y0 = max(aMinY, (int)ceil(mPFPoints[ind[0]].mY-0.5 + mTransY));		/* ymin of polygon */
    y1 = min(aMaxY, (int)floor(mPFPoints[ind[mPFNumVertices-1]].mY-0.5 + mTransY));	/* ymax of polygon */

    for (y=y0; y<=y1; y++)
	{
		// step through scanlines
		// scanline y is at y+.5 in continuous coordinates

		// check vertices between previous scanline and current one, if any
		for (; (k < mPFNumVertices) && (mPFPoints[ind[k]].mY + mTransY <= y + 0.5); k++)
		{
			// to simplify, if mPFPoints.mY=y+.5, pretend it's above
			// invariant: y-.5 < mPFPoints[i].mY <= y+.5
			i = ind[k];
			// insert or delete edges before and after vertex i (i-1 to i,
			// and i to i+1) from active list if they cross scanline y

			j = i>0 ? i-1 : mPFNumVertices-1;	// vertex previous to i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(j);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(j, y);

			j = i<mPFNumVertices-1 ? i+1 : 0;	// vertex next after i
			if (mPFPoints[j].mY + mTransY <= y-0.5)	// old edge, remove from active list
				PFDelete(i);
			else if (mPFPoints[j].mY + mTransY > y+0.5)	// new edge, add to active list
				PFInsert(i, y);
		}

		// sort active edge list by active[j].mX
		qsort(mPFActiveEdgeList, mPFNumActiveEdges, sizeof mPFActiveEdgeList[0], PFCompareActive);

		// draw horizontal segments for scanline y
		for (j = 0; j < mPFNumActiveEdges; j += 2)
		{	// draw horizontal segments
			// span 'tween j & j+1 is inside, span tween j+1 & j+2 is outside
			xl = (int) ceil(mPFActiveEdgeList[j].mX-0.5);		// left end of span
			int lErr = int((fabs((mPFActiveEdgeList[j].mX-0.5) - xl)) * 255);
			if (xl<aMinX)
			{
				xl = aMinX;
				lErr = 255;
			}
			xr = (int) floor(mPFActiveEdgeList[j+1].mX-0.5);	// right end of span
			int rErr = int((fabs((mPFActiveEdgeList[j+1].mX-0.5) - xr)) * 255);
			if (xr>aMaxX)
			{
				xr = aMaxX;
				rErr = 255;
			}

			if ((xl <= xr) && (aSpanPos < MAX_TEMP_SPANS))
			{
				RenderDevice::Span* aSpan = &aSpans[aSpanPos++];
				aSpan->mY = y;
				aSpan->mX = xl;
				aSpan->mWidth = xr - xl + 1;

				int aRow = y - aCoverTop;
				uint8* coverRow = coverPtr + aCoverWidth * aRow;
				if (xr == xl)
				{
					coverRow[xl-aCoverLeft] = min(255, coverRow[xl-aCoverLeft] + ((lErr*rErr)>>8));
				}
				else
				{
					if (fabs(mPFActiveEdgeList[j].mDX) > 1.0f) // mostly horizontal on the left edge
					{
						double m = 1.0 / mPFActiveEdgeList[j].mDX,
								b = mPFActiveEdgeList[j].b,
								c = fabs(mPFActiveEdgeList[j].mDX);
						do
						{
							double _y =	m * xl + b;
							lErr = min(255, int(fabs((_y) - y - .5) * 255));
							coverRow[xl-aCoverLeft] = min(255, coverRow[xl-aCoverLeft] + lErr);
							xl++;
							c -= 1.0;
						} while (xl <= xr && c > 0);
					}
					else
					{
						coverRow[xl-aCoverLeft] = min(255, coverRow[xl-aCoverLeft] + lErr);
						xl++;
					}

					if (fabs(mPFActiveEdgeList[j+1].mDX) > 1.0f) // mostly horizontal on the right edge
					{
						double m = 1.0 / mPFActiveEdgeList[j+1].mDX,
								b = mPFActiveEdgeList[j+1].b,
								c = fabs(mPFActiveEdgeList[j+1].mDX);
						do
						{
							double _y =	m * xr + b;
							rErr = min(255, int(fabs((_y) - y - .5) * 255));
							coverRow[xr-aCoverLeft] = min(255, coverRow[xr-aCoverLeft] + rErr);
							xr--;
							c -= 1.0;
						} while (xr >= xl && c > 0);
					}
					else
					{
						coverRow[xr-aCoverLeft] = min(255, coverRow[xr-aCoverLeft] + rErr);
						xr--;
					}

					if (xl <= xr)
						memset(&coverRow[xl-aCoverLeft], 255, xr-xl+1);
				}
			}

			mPFActiveEdgeList[j].mX += mPFActiveEdgeList[j].mDX;	// increment edge coords
			mPFActiveEdgeList[j+1].mX += mPFActiveEdgeList[j+1].mDX;
		}
	}

	RenderDevice* aDevice = mRenderDevice;
	const Color& aColor = GetFinalColor();
	aDevice->FillScanLinesWithCoverage(aSpans, aSpanPos, aColor, mDrawMode, coverPtr, aCoverLeft, aCoverTop, aCoverWidth, aCoverHeight);

	if (coverPtr != aCoverageBuffer) delete[] coverPtr;
	delete[] ind;
	delete[] mPFActiveEdgeList;
}

/////////////// text (cont.) ///////////////

int Graphics::WriteString(const SexyString& theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength, int theOldColor)
{
	if (theOldColor==-1)
		theOldColor = GetFinalColor().ToInt();

	if (drawString)
	{
		switch (theJustification)
		{
		case 0:
			theX += (theWidth - WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor))/2;
			break;
		case 1:
			theX += theWidth - WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor);
			break;
		}
	}

	if(theLength<0 || theOffset+theLength>(int)theString.length())
		theLength = (int)theString.length();
	else
		theLength = theOffset + theLength;


	SexyString aString;
	int aXOffset = 0;

	for (int i = theOffset; i < theLength; i++)
	{
		if ((theString[i] == '^') && mWriteColoredString)
		{
			if (i+1<theLength && theString[i+1] == '^') // literal '^'
			{
				aString += _S('^');
				i++;
			}
			else if (i>theLength-8) // badly formatted color specification
				break;
			else // change color instruction
			{
				uint32 aColor = 0;
				if (theString[i+1]==_S('o'))
				{
					if (sexystrncmp(theString.c_str()+i+1, _S("oldclr"), 6) == 0)
						aColor = theOldColor;
				}
				else
				{
					for (int aDigitNum = 0; aDigitNum < 6; aDigitNum++)
					{
						SexyChar aChar = theString[i+aDigitNum+1];
						int aVal = 0;

						if ((aChar >= _S('0')) && (aChar <= _S('9')))
							aVal = aChar - _S('0');
						else if ((aChar >= _S('A')) && (aChar <= _S('F')))
							aVal = (aChar - _S('A')) + 10;
						else if ((aChar >= _S('a')) && (aChar <= _S('f')))
							aVal = (aChar - _S('a')) + 10;

						aColor += (aVal << ((5 - aDigitNum) * 4));
					}
				}

				if (drawString)
				{
					DrawString(aString, theX + aXOffset, theY);
					SetColor(Color((aColor >> 16) & 0xFF, (aColor >> 8) & 0xFF, (aColor) & 0xFF, GetColor().mAlpha));
				}

				i += 7;

				aXOffset += GetFont()->StringWidth(aString);

				aString = _S("");
			}
		}
		else
			aString += theString[i];
	}

	if (drawString)
	{
		DrawString(aString, theX + aXOffset, theY);
	}

	aXOffset += GetFont()->StringWidth(aString);

	return aXOffset;
}

static int WriteWordWrappedHelper(Graphics *g, const SexyString& theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength, int theOldColor, int theMaxChars)
{
	if (theOffset+theLength>theMaxChars)
	{
		theLength = theMaxChars-theOffset;
		if (theLength<=0)
			return -1;
	}

	return g->WriteString(theString,theX,theY,theWidth,theJustification,drawString,theOffset,theLength,theOldColor);
}

int	Graphics::WriteWordWrapped(const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification, int *theMaxWidth, int theMaxChars, int *theLastWidth, int *theLineCount, bool drawString)
{
	Color anOrigColor = GetColor();
	int anOrigColorInt = anOrigColor.ToInt();
	if ((anOrigColorInt&0xFF000000)==0xFF000000)
		anOrigColorInt &= ~0xFF000000;

	if (theMaxChars<0)
		theMaxChars = (int)theLine.length();

	Font* aFont = GetFont();

	int aYOffset = aFont->GetAscent() - aFont->GetAscentPadding();

	if (theLineSpacing == -1)
		theLineSpacing = aFont->GetLineSpacing();

	SexyString aCurString;
	int aLength;
	int aCurPos = 0;
	int aLineStartPos = 0;
	int aCurWidth = 0;
	SexyChar aCurChar = 0;
	SexyChar aPrevChar = 0;
	int aSpacePos = -1;
	int aMaxWidth = 0;
	int aLineCount = 0;
	int anIndentX = 0;

	if (theLastWidth != NULL)
	{
		anIndentX = *theLastWidth;
		aCurWidth = anIndentX;
	}

	while (aCurPos < theLine.length())
	{
		aCurChar = theLine[aCurPos];
		if(aCurChar==_S('^') && mWriteColoredString) // Handle special color modifier
		{
			if(aCurPos+1<theLine.length())
			{
				if(theLine[aCurPos+1]==_S('^'))
					aCurPos++; // literal '^' -> just skip the extra '^'
				else
				{
					aCurPos+=8;
					continue; // skip the color specifier when calculating the width
				}
			}
		}
		else if(aCurChar==_S(' '))
			aSpacePos = aCurPos;
		else if(aCurChar==_S('\n'))
		{
			aCurWidth = theRect.mWidth+1; // force word wrap
			aSpacePos = aCurPos;
			aCurPos++; // skip enter on next go round
		}

		aCurWidth += aFont->CharWidthKern(aCurChar, aPrevChar);
		aPrevChar = aCurChar;

		if(aCurWidth > theRect.mWidth) // need to wrap
		{
			int aWrittenWidth;
			aLineCount++;
			if(aSpacePos!=-1)
			{
				int aPhysPos = theRect.mY + aYOffset + (int)mTransY;
				if ((aPhysPos >= mClipRect.mY) && (aPhysPos < mClipRect.mY + mClipRect.mHeight + theLineSpacing))
				{
					WriteWordWrappedHelper(this, theLine, theRect.mX + anIndentX, theRect.mY + aYOffset, theRect.mWidth,
						theJustification, drawString, aLineStartPos, aSpacePos-aLineStartPos, anOrigColorInt, theMaxChars);
				}

				aWrittenWidth = aCurWidth + anIndentX;

				if (aWrittenWidth<0)
					break;

				aCurPos = aSpacePos+1;
				if (aCurChar != _S('\n'))
				{
					while (aCurPos<theLine.length() && theLine[aCurPos]==_S(' '))
						aCurPos++;
				}
				aLineStartPos = aCurPos;
			}
			else
			{
				if(aCurPos<aLineStartPos+1)
					aCurPos++; // ensure at least one character gets written

				aWrittenWidth = WriteWordWrappedHelper(this, theLine, theRect.mX + anIndentX, theRect.mY + aYOffset, theRect.mWidth,
					theJustification, drawString, aLineStartPos, aCurPos-aLineStartPos, anOrigColorInt, theMaxChars);

				if (aWrittenWidth<0)
					break;

				if (theMaxWidth!=NULL && aWrittenWidth>*theMaxWidth)
					*theMaxWidth = aWrittenWidth;
				if (theLastWidth!=NULL)
					*theLastWidth = aWrittenWidth;
			}

			if (aWrittenWidth > aMaxWidth)
				aMaxWidth = aWrittenWidth;

			aLineStartPos = aCurPos;
			aSpacePos = -1;
			aCurWidth = 0;
			aPrevChar = 0;
			anIndentX = 0;
			aYOffset += theLineSpacing;
		}
		else
			aCurPos++;
	}

	aLength = (int)theLine.length();
	if (aLineStartPos < aLength) // write the last piece
	{
		int aWrittenWidth = WriteWordWrappedHelper(this, theLine, theRect.mX + anIndentX, theRect.mY + aYOffset, theRect.mWidth,
			theJustification, drawString, aLineStartPos, aLength-aLineStartPos, anOrigColorInt, theMaxChars);

		if (aWrittenWidth>=0)
		{
			if (aWrittenWidth > aMaxWidth)
				aMaxWidth = aWrittenWidth;

			if (theMaxWidth!=NULL && aWrittenWidth>*theMaxWidth)
				*theMaxWidth = aWrittenWidth;
			if (theLastWidth!=NULL)
				*theLastWidth = aWrittenWidth;

			aYOffset += theLineSpacing;
		}
	}
	else if (aCurChar == '\n')
	{
		aYOffset += theLineSpacing;
		if (theLastWidth != NULL)
			*theLastWidth = 0;
	}

	SetColor(anOrigColor);

	if (theMaxWidth!=NULL)
		*theMaxWidth = aMaxWidth;
	if (theLineCount!=NULL)
		*theLineCount = aLineCount;

	return aYOffset + aFont->GetDescent() - theLineSpacing;
}

/////////////// image boxes / strips ///////////////

void Graphics::DrawImageBoxStretch(const Rect& theSrc, const Rect& theDest, Image* theComponentImage)
{
	if (theSrc.mWidth <= 0 || theSrc.mHeight <= 0)
		return;

	int cw = theSrc.mWidth / 3;
	int ch = theSrc.mHeight / 3;
	int cx = theSrc.mX;
	int cy = theSrc.mY;
	int cmw = theSrc.mWidth - cw * 2;
	int cmh = theSrc.mHeight - ch * 2;
	int dcw = cw;
	int dch = ch;
	if (theDest.mWidth < cw * 2)
	{
		dcw = theDest.mWidth / 2;
		if (theDest.mWidth & 1)
			dcw++;
	}
	if (theDest.mHeight < ch * 2)
	{
		dch = theDest.mHeight / 2;
		if (theDest.mHeight & 1)
			dch++;
	}

	DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY, dcw, dch), Rect(cx, cy, cw, ch));
	DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY, dcw, dch), Rect(cx + cw + cmw, cy, cw, ch));
	DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY + theDest.mHeight - dch, dcw, dch), Rect(cx, cy + ch + cmh, cw, ch));
	DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY + theDest.mHeight - dch, dcw, dch), Rect(cx + cw + cmw, cy + ch + cmh, cw, ch));

	if (theDest.mWidth - dcw * 2 > 0)
	{
		DrawImage(theComponentImage, Rect(theDest.mX + dcw, theDest.mY, theDest.mWidth - dcw * 2, dch), Rect(cx + cw, cy, cmw, ch));
		DrawImage(theComponentImage, Rect(theDest.mX + dcw, theDest.mY + theDest.mHeight - dch, theDest.mWidth - dcw * 2, dch), Rect(cx + cw, cy + ch + cmh, cmw, ch));
	}
	if (theDest.mHeight - dch * 2 > 0)
	{
		DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY + dch, dcw, theDest.mHeight - dch * 2), Rect(cx, cy + ch, cw, cmh));
		DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY + dch, dcw, theDest.mHeight - dch * 2), Rect(cx + cw + cmw, cy + ch, cw, cmh));
	}
	if (theDest.mWidth - dcw * 2 > 0 && theDest.mHeight - dch * 2 > 0)
		DrawImage(theComponentImage, Rect(theDest.mX + dcw, theDest.mY + dch, theDest.mWidth - dcw * 2, theDest.mHeight - dch * 2), Rect(cx + cw, cy + ch, cmw, cmh));
}

void Graphics::DrawImageBox(const Rect& theSrc, const Rect& theDest, Image* theComponentImage)
{
	if (theSrc.mWidth <= 0 || theSrc.mHeight <= 0)
		return;

	int cw = theSrc.mWidth / 3;
	int ch = theSrc.mHeight / 3;
	int cx = theSrc.mX;
	int cy = theSrc.mY;
	int cmw = theSrc.mWidth - cw * 2;
	int cmh = theSrc.mHeight - ch * 2;
	int dcw = cw;
	int dch = ch;
	bool stretched = false;
	if (theDest.mWidth < cw * 2)
	{
		dcw = theDest.mWidth / 2;
		if (theDest.mWidth & 1)
			dcw++;
		stretched = true;
	}
	if (theDest.mHeight < ch * 2)
	{
		dch = theDest.mHeight / 2;
		if (theDest.mHeight & 1)
			dch++;
		stretched = true;
	}
	Rect aClipRect = mClipRect;

	if (stretched)
	{
		DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY, dcw, dch), Rect(cx, cy, cw, ch));
		DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY, dcw, dch), Rect(cx + cw + cmw, cy, cw, ch));
		DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY + theDest.mHeight - dch, dcw, dch), Rect(cx, cy + ch + cmh, cw, ch));
		DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY + theDest.mHeight - dch, dcw, dch), Rect(cx + cw + cmw, cy + ch + cmh, cw, ch));

		ClipRect(theDest.mX + dcw, theDest.mY, theDest.mWidth - dcw * 2, theDest.mHeight);
		for (int aCol = 0; aCol < (theDest.mWidth - cw * 2 + cmw - 1) / cmw; aCol++)
		{
			DrawImage(theComponentImage, Rect(theDest.mX + dcw + aCol * cmw, theDest.mY, cmw, dch), Rect(cx + cw, cy, cmw, ch));
			DrawImage(theComponentImage, Rect(theDest.mX + dcw + aCol * cmw, theDest.mY + theDest.mHeight - dch, cmw, dch), Rect(cx + cw, cy + ch + cmh, cmw, ch));
		}
		mClipRect = aClipRect;

		ClipRect(theDest.mX, theDest.mY + dch, theDest.mWidth, theDest.mHeight - dch * 2);
		for (int aRow = 0; aRow < (theDest.mHeight - ch * 2 + cmh - 1) / cmh; aRow++)
		{
			DrawImage(theComponentImage, Rect(theDest.mX, theDest.mY + dch + aRow * cmh, dcw, cmh), Rect(cx, cy + ch, cw, cmh));
			DrawImage(theComponentImage, Rect(theDest.mX + theDest.mWidth - dcw, theDest.mY + dch + aRow * cmh, dcw, cmh), Rect(cx + cw + cmw, cy + ch, cw, cmh));
		}
		mClipRect = aClipRect;

		ClipRect(theDest.mX + dcw, theDest.mY + dch, theDest.mWidth - dcw * 2, theDest.mHeight - dch * 2);
		for (int aCol = 0; aCol < (theDest.mWidth - dcw * 2 + cmw - 1) / cmw; aCol++)
			for (int aRow = 0; aRow < (theDest.mHeight - dch * 2 + cmh - 1) / cmh; aRow++)
				DrawImage(theComponentImage, theDest.mX + dcw + aCol * cmw, theDest.mY + dch + aRow * cmh, Rect(cx + dcw, cy + dch, cmw, cmh));
	}
	else
	{
		DrawImage(theComponentImage, theDest.mX, theDest.mY, Rect(cx, cy, cw, ch));
		DrawImage(theComponentImage, theDest.mX + theDest.mWidth - cw, theDest.mY, Rect(cx + cw + cmw, cy, cw, ch));
		DrawImage(theComponentImage, theDest.mX, theDest.mY + theDest.mHeight - ch, Rect(cx, cy + ch + cmh, cw, ch));
		DrawImage(theComponentImage, theDest.mX + theDest.mWidth - cw, theDest.mY + theDest.mHeight - ch, Rect(cx + cw + cmw, cy + ch + cmh, cw, ch));

		ClipRect(theDest.mX + cw, theDest.mY, theDest.mWidth - cw * 2, theDest.mHeight);
		for (int aCol = 0; aCol < (theDest.mWidth - cw * 2 + cmw - 1) / cmw; aCol++)
		{
			DrawImage(theComponentImage, theDest.mX + cw + aCol * cmw, theDest.mY, Rect(cx + cw, cy, cmw, ch));
			DrawImage(theComponentImage, theDest.mX + cw + aCol * cmw, theDest.mY + theDest.mHeight - ch, Rect(cx + cw, cy + ch + cmh, cmw, ch));
		}
		mClipRect = aClipRect;

		ClipRect(theDest.mX, theDest.mY + ch, theDest.mWidth, theDest.mHeight - ch * 2);
		for (int aRow = 0; aRow < (theDest.mHeight - ch * 2 + cmh - 1) / cmh; aRow++)
		{
			DrawImage(theComponentImage, theDest.mX, theDest.mY + ch + aRow * cmh, Rect(cx, cy + ch, cw, cmh));
			DrawImage(theComponentImage, theDest.mX + theDest.mWidth - cw, theDest.mY + ch + aRow * cmh, Rect(cx + cw + cmw, cy + ch, cw, cmh));
		}
		mClipRect = aClipRect;

		ClipRect(theDest.mX + cw, theDest.mY + ch, theDest.mWidth - cw * 2, theDest.mHeight - ch * 2);
		for (int aCol = 0; aCol < (theDest.mWidth - cw * 2 + cmw - 1) / cmw; aCol++)
			for (int aRow = 0; aRow < (theDest.mHeight - ch * 2 + cmh - 1) / cmh; aRow++)
				DrawImage(theComponentImage, theDest.mX + cw + aCol * cmw, theDest.mY + ch + aRow * cmh, Rect(cx + cw, cy + ch, cmw, cmh));
	}
	mClipRect = aClipRect;
}

void Graphics::DrawTrianglesTexStrip(Image* theTexture, const TriVertex theVertices[], int theNumTriangles, const Color& theColor, int theDrawMode, float tx, float ty, bool blend)
{
	SetAsCurrentContext();

	TriVertex aVertices[100][3];
	int aTriNum = 0;
	while (aTriNum < theNumTriangles)
	{
		int aMaxTriangles = std::min(100, theNumTriangles - aTriNum);
		for (int i = 0; i < aMaxTriangles; i++)
		{
			aVertices[i][0] = theVertices[aTriNum];
			aVertices[i][1] = theVertices[aTriNum + 1];
			aVertices[i][2] = theVertices[aTriNum + 2];
			aTriNum++;
		}
		mRenderDevice->BltTriangles(theTexture, aVertices, aMaxTriangles, theColor, theDrawMode, tx, ty, blend);
	}
}
