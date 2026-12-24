//
//  PrimeGlyphMesh.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-19.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/PrimeText/PrimeGlyphMesh.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/DeviceImage.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

PrimeGlyphMesh::PrimeGlyphMesh()
	: mAllocator(NULL)
	, mGlyphCache(NULL)
	, mCacheTextureInfo(NULL)
	, mLineLayout(NULL)
	, mColor(0xff000000)
	, mTextStyleColorEnabled(false)
	, mClippingEnabled(false)
	, mClipLeft(-100000.0f)
	, mClipTop(-100000.0f)
	, mClipRight(100000.0f)
	, mClipBottom(100000.0f)
	, mTriangles(NULL)
	, mTrianglesTmp(NULL)
{
	mIsUsedMVPFlag = false;
	mIsMVPDirty = true;
	mScaleToApply = false;
}

PrimeGlyphMesh::~PrimeGlyphMesh()
{
	Shutdown();
}

bool PrimeGlyphMesh::Init(EA::Allocator::ICoreAllocator* allocator, EA::Text::GlyphCache* glyphCache)
{
	mAllocator = allocator;
	mGlyphCache = glyphCache;
	EA::Allocator::EASTLICoreAllocator aAllocator("EAText::PrimeGlyphMesh::mTextures", allocator);
	mTextures.set_allocator(aAllocator);
	return true;
}

bool PrimeGlyphMesh::Shutdown()
{
	mTextures.set_capacity(0);
	ClearSexyVerts();
	return true;
}

bool PrimeGlyphMesh::Reserve(uint32_t glyphCapacity)
{
	AllocateSexyVerts(glyphCapacity);
	return true;
}

/////////////// Accessors ///////////////

void PrimeGlyphMesh::SetLineLayout(EA::Text::LineLayout* pLineLayout)
{
	mLineLayout = pLineLayout;
}

void PrimeGlyphMesh::SetTextStyleColorEnabled(bool enabled)
{
	mTextStyleColorEnabled = enabled;
}

void PrimeGlyphMesh::SetColorRGBA(uint32_t color)
{
	mColor = color;
}

void PrimeGlyphMesh::SetColor(uint32_t color)
{
	mColor = (color & 0xff00ff00) | ((color >> 16) & 0xff) | ((color & 0xff) << 16);
}

void PrimeGlyphMesh::SetClippingEnabled(bool enabled)
{
	mClippingEnabled = enabled;
}

bool PrimeGlyphMesh::IsClippingEnabled() const
{
	return mClippingEnabled;
}

void PrimeGlyphMesh::SetClippingRect(float left, float top, float right, float bottom)
{
	mClipLeft = left;
	mClipTop = top;
	mClipRight = right;
	mClipBottom = bottom;
}

void PrimeGlyphMesh::SetPostScale(float scaleX, float scaleY, float originX, float originY, float width, float height)
{
	mScaleToApply = true;
	mScaleX = scaleX;
	mScaleY = scaleY;
	mScaleOriginX = originX;
	mScaleOriginY = originY;
	mScaleWidth = width;
	mScaleHeight = height;
}

void PrimeGlyphMesh::SetMVPMatrix(float left, float right, float top, float bottom)
{
	mIsMVPDirty = true;
	mIsUsedMVPFlag = true;
	mMVP[1] = 0;
	mMVP[2] = 0;
	mMVP[3] = 0;
	mMVP[4] = 0;
	mMVP[6] = 0;
	mMVP[7] = 0;
	mMVP[8] = 0;
	mMVP[9] = 0;
	mMVP[10] = 1.0f;
	mMVP[11] = 0;
	mMVP[0] = 2.0f / (right - left);
	mMVP[13] = 1.0f;
	mMVP[12] = -1.0f;
	mMVP[14] = 0;
	mMVP[15] = 1.0f;
	mMVP[5] = 2.0f / (top - bottom);
}

void PrimeGlyphMesh::SetMVPMatrix(float* mat)
{
	memcpy(mMVP, mat, sizeof(mMVP));
	mIsMVPDirty = true;
	mIsUsedMVPFlag = true;
}

/////////////// Vertex storage ///////////////

void PrimeGlyphMesh::ClearSexyVerts()
{
	if (mTriangles != NULL)
	{
		delete[] mTriangles;
		mTriangles = NULL;
	}
	if (mTrianglesTmp != NULL)
	{
		delete[] mTrianglesTmp;
		mTrianglesTmp = NULL;
	}
	mIsMVPDirty = true;
}

void PrimeGlyphMesh::AllocateSexyVerts(int glyphCount)
{
	ClearSexyVerts();
	mTriangles = new SexyVertex_Triangle[glyphCount * 2];
	mTrianglesNum = glyphCount * 2;
}

/////////////// Build ///////////////

void PrimeGlyphMesh::Build(float fYScale)
{
	BuildBegin();
	BuildPart(fYScale);
	BuildEnd();
}

bool PrimeGlyphMesh::BuildBegin(uint32_t glyphCount)
{
	mTextures.clear();
	ClearSexyVerts();
	if (mLineLayout != NULL)
	{
		if (glyphCount == 0xffffffff)
			glyphCount = mLineLayout->mGlyphLayoutInfoArray.size();
		Reserve(glyphCount);
	}
	return true;
}

void PrimeGlyphMesh::SaveStates()
{
}

void PrimeGlyphMesh::RestoreStates()
{
}

/////////////// Drawing ///////////////

void PrimeGlyphMesh::BuildEnd()
{
	uint32_t aCount = mGlyphCache->GetTextureInfoCount();
	for (uint32_t i = 0; i < aCount; i++)
	{
		if (mGlyphCache->IsUpdating(mGlyphCache->GetTextureInfo(i)))
			mGlyphCache->EndUpdate(mGlyphCache->GetTextureInfo(i));
	}
}

void PrimeGlyphMesh::Draw(Graphics* g, uint32_t glyphIndexBegin, uint32_t glyphIndexEnd)
{
	size_t aTextureCount = mTextures.size();
	if (aTextureCount == 0)
		return;

	SaveStates();
	for (uint32_t i = 0; i < aTextureCount; i++)
		Draw_Characters(g, i, i == aTextureCount - 1);
	RestoreStates();
}

void PrimeGlyphMesh::Draw_Characters(Graphics* g, int32 textureIndex, bool isLastTexture)
{
	TextureUsageInfo& aInfo = mTextures[textureIndex];
	int aFirst = aInfo.mTriangleFirst;
	int aCount;
	if (isLastTexture)
		aCount = mTrianglesUsed - aFirst;
	else
		aCount = mTextures[textureIndex + 1].mTriangleFirst - aFirst;
	Draw_CharacterTriangles(g, aInfo.mImage, mTriangles + aFirst, aCount);
}

void PrimeGlyphMesh::Draw_DebugCharacterRects(Graphics* g, SexyVertex2D firstVertex[][3], int32 triangleCount)
{
	for (int i = 0; i < triangleCount / 2; i++)
	{
		SexyVertex2D* aVerts = firstVertex[i * 2];
		Rect aRect;
		aRect.mX = (int)aVerts[0].x;
		aRect.mY = (int)aVerts[0].y;
		aRect.mWidth = (int)(aVerts[2].x - (float)aRect.mX);
		aRect.mHeight = (int)(aVerts[1].y - (float)aRect.mY);
		g->DrawRect(aRect.mX, aRect.mY, aRect.mWidth, aRect.mHeight);
	}
}

void PrimeGlyphMesh::Draw_CharacterTriangles(Graphics* g, Image* image, SexyVertex2D firstVertex[][3], int32_t triangleCount)
{
	if (mColor == 0 && !mTextStyleColorEnabled)
		return;

	Graphics3D* a3D = g->Get3D();
	Color aColor = Color::FromInt(mColor);

	if (mIsUsedMVPFlag && mIsMVPDirty)
	{
		for (int i = 0; i < triangleCount; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				float aX = firstVertex[i][j].x;
				float aY = firstVertex[i][j].y;
				firstVertex[i][j].x = aX * mMVP[0] + aY * mMVP[1] + mMVP[2];
				firstVertex[i][j].y = aX * mMVP[3] + aY * mMVP[4] + mMVP[5];
			}
		}
		mIsMVPDirty = false;
	}

	g->SetColor(aColor);
	bool aColorize = g->GetColorizeImages();
	g->SetColorizeImages(true);
	if (mScaleToApply)
	{
		SexyMatrix3 aMatrix = CalculateScaleTransform(g->mTransX, g->mTransY);
		a3D->PushTransform(aMatrix, true);
		g->DrawTrianglesTex(image, firstVertex, triangleCount, aColor, 0, g->mTransX, g->mTransY, g->mLinearBlend, &g->mClipRect);
		a3D->PopTransform();
	}
	else
	{
		g->DrawTrianglesTex(image, firstVertex, triangleCount);
	}
	g->SetColorizeImages(aColorize);
}

SexyMatrix3 PrimeGlyphMesh::CalculateScaleTransform(float startOffsetX, float startOffsetY)
{
	SexyMatrix3 aMatrix;
	aMatrix.LoadIdentity();
	aMatrix.m00 = mScaleX;
	aMatrix.m11 = mScaleY;
	float aX = startOffsetX + mScaleOriginX;
	float aY = startOffsetY + mScaleOriginY;
	float aShiftX = (mScaleWidth * 0.5f) * (mScaleX + -1.0f);
	float aShiftY = (mScaleHeight * 0.5f) * (mScaleY + -1.0f);
	aMatrix.m02 = aX * (1.0f - mScaleX) - aShiftX;
	aMatrix.m12 = aY * (1.0f - mScaleY) - aShiftY;
	return aMatrix;
}
