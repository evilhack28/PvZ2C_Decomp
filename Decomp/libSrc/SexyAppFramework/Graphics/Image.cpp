//
//  Image.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-03.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Image.h"
#include "SexyAppFramework/RenderDevice.h"
#include "SexyAppFramework/IGraphicsDriver.h"
#include "SexyAppFramework/ResourceManager.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "ImageLib/ImageLib.h"
#include "ReflectionBuilder.h"
#include <string.h>

using namespace Sexy;

/////////////// ImageLib::Image ///////////////

namespace ImageLib
{

Image::Image()
{
    mWidth = 0;
    mHeight = 0;
    mBits = NULL;
    mOriginalSizeBytes = 0;
}

Image::Image(Image* theImage)
{
    mWidth = theImage->mWidth;
    mHeight = theImage->mHeight;
    mBits = new uint32[mWidth * mHeight];
    memcpy(mBits, theImage->GetBits(), mWidth * mHeight * 4);
    mOriginalSizeBytes = theImage->mOriginalSizeBytes;
}

Image::~Image()
{
    delete[] mBits;
}

int Image::GetWidth()
{
    return mWidth;
}

int Image::GetHeight()
{
    return mHeight;
}

uint32* Image::GetBits()
{
    return mBits;
}

}

/////////////// Lifecycle ///////////////

Sexy::Image::Image() :
	mImageFlags(ImageFlags(0)),
	mRenderData(NULL),
	mAtlasImage(RtId())
{
	mAtlasStartX = 0;
	mAtlasStartY = 0;
	mAtlasEndX = 0;
	mAtlasEndY = 0;

	mWidth = 0;
	mHeight = 0;

	mNumRows = 1;
	mNumCols = 1;

	mDrawn = false;
	mpCachedImageAtlasUVInfo = NULL;
}

Sexy::Image::Image(const Image& theImage) :
	mImageFlags(theImage.mImageFlags),
	mRenderData(NULL),
	mWidth(theImage.mWidth),
	mHeight(theImage.mHeight),
	mNumRows(theImage.mNumRows),
	mNumCols(theImage.mNumCols),
	mAtlasImage(theImage.mAtlasImage),
	mAtlasStartX(theImage.mAtlasStartX),
	mAtlasStartY(theImage.mAtlasStartY),
	mAtlasEndX(theImage.mAtlasEndX),
	mAtlasEndY(theImage.mAtlasEndY)
{
	mDrawn = false;
	mpCachedImageAtlasUVInfo = new CachedImageAtlasUVInfo();
	*mpCachedImageAtlasUVInfo = *theImage.mpCachedImageAtlasUVInfo;
}

Sexy::Image::~Image()
{
	if (HasImageFlag(ImageFlag_UngroupedSharedImage) && gSexyAppBase != NULL && gSexyAppBase->mResourceManager != NULL)
		gSexyAppBase->mResourceManager->RemoveUngroupedSharedImage(this);

	if (mpCachedImageAtlasUVInfo != NULL)
	{
		delete mpCachedImageAtlasUVInfo;
		mpCachedImageAtlasUVInfo = NULL;
	}
}

/////////////// Accessors ///////////////

int Sexy::Image::GetWidth()
{
	return mWidth;
}

int Sexy::Image::GetHeight()
{
	return mHeight;
}

int Sexy::Image::GetCelHeight()
{
	return mHeight / mNumRows;
}

int Sexy::Image::GetCelWidth()
{
	return mWidth / mNumCols;
}

int Sexy::Image::GetCelCount()
{
	return mNumCols * mNumRows;
}

Rect Sexy::Image::GetCelRect(int theCel)
{
	int h = GetCelHeight();
	int w = GetCelWidth();
	int x = (theCel % mNumCols) * w;
	int y = (theCel / mNumCols) * h;

	return Rect(x, y, w, h);
}

Rect Sexy::Image::GetCelRect(int theCol, int theRow)
{
	int h = GetCelHeight();
	int w = GetCelWidth();
	int x = theCol * w;
	int y = theRow * h;

	return Rect(x, y, w, h);
}

void Sexy::Image::CopyAttributes(Image* from)
{
	mNumCols = from->mNumCols;
	mNumRows = from->mNumRows;
}

/////////////// Render data ///////////////

void Sexy::Image::CreateRenderData()
{
	MemoryImage* aMemoryImage = AsMemoryImage();
	if (aMemoryImage != NULL && gSexyAppBase->mGraphicsDriver != NULL && gSexyAppBase->mGraphicsDriver->GetRenderDevice3D() != NULL)
		gSexyAppBase->mGraphicsDriver->GetRenderDevice3D()->CreateImageRenderData(aMemoryImage);
}

/////////////// Reflection ///////////////

namespace Sexy
{

RT_CLASS_IMPLEMENT_ABSTRACT(Image);

void Image::StaticClassInit()
{
	StaticGetClass()->SetInfoClass(InfoClass::StaticGetClass());

	REFLECTION_CLASSBUILDER_BEGIN(Image);
		REFLECTION_CLASSBUILDER_RTCLASS_BIND;
		REFLECTION_CLASSBUILDER_FIELD(std::string, mFilePath);
		REFLECTION_CLASSBUILDER_FIELD(int, mWidth);
		REFLECTION_CLASSBUILDER_FIELD(int, mHeight);
		REFLECTION_CLASSBUILDER_FIELD(int, mNumRows);
		REFLECTION_CLASSBUILDER_FIELD(int, mNumCols);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Image>, mAtlasImage);
		REFLECTION_CLASSBUILDER_FIELD(int, mAtlasStartX);
		REFLECTION_CLASSBUILDER_FIELD(int, mAtlasStartY);
		REFLECTION_CLASSBUILDER_FIELD(int, mAtlasEndX);
		REFLECTION_CLASSBUILDER_FIELD(int, mAtlasEndY);
		REFLECTION_CLASSBUILDER_COMMANDPROPERTY_AUTO_INSTANCE_READONLY(std::string, summary, ToString);
	REFLECTION_CLASSBUILDER_END(Image);
}

}
