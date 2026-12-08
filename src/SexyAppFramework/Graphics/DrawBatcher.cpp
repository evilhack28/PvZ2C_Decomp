//
//  DrawBatcher.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "PIEffect.h"
#include "Graphics.h"
#include "RenderDevice.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

DrawBatcher::DrawBatcher()
{
	mDrawVertexIdx = 0;
	mUseDrawPrimitive = false;
}

/////////////// Drawing ///////////////

void DrawBatcher::FlushTriQueue()
{
	if (mDrawVertexIdx != 0)
	{
		if (mUseDrawPrimitive || mCurImage == NULL)
		{
			mCurRenderDevice3D->SetTexture(0, mCurImage);
			mCurRenderDevice3D->DrawPrimitiveEx(SexyVertex2D::FVF, Graphics3D::PT_TriangleList, (SexyVertex*)mDrawVertexList, mDrawVertexIdx, Color::White, mCurDrawMode, mCurTransX, mCurTransY, true, 0);
		}
		else
			mCurRenderDevice3D->BltTriangles(mCurImage, mDrawVertexList, mDrawVertexIdx, Color::White, mCurDrawMode, mCurTransX, mCurTransY, true);
		mDrawVertexIdx = 0;
	}
}

void DrawBatcher::Setup(Graphics* g)
{
	FlushTriQueue();
	mCurTransX = g->mTransX - 0.5f;
	mCurTransY = g->mTransY - 0.5f;
	Graphics3D* g3D = g->Get3D();
	mCurRenderDevice3D = g3D ? g3D->GetRenderDevice() : NULL;
	mCurDrawMode = 0;
}

SexyVertex2D* DrawBatcher::StartVertexSection(Image* theImage, int theDrawMode, int theCount)
{
	if ((mCurDrawMode != theDrawMode) || (mCurImage != theImage) || (mDrawVertexIdx + theCount / 3 >= 1024))
	{
		FlushTriQueue();
		mCurDrawMode = theDrawMode;
		mCurImage = theImage;
	}

	SexyVertex2D* aVertices = mDrawVertexList[mDrawVertexIdx];
	mDrawVertexIdx += theCount / 3;
	return aVertices;
}
