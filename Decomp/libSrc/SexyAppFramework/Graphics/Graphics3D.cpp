//
//  Graphics3D.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "Graphics.h"
#include "RenderDevice.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

Graphics3D::Graphics3D(Graphics* inGraphics, RenderDevice3D* inRenderDevice, const HRenderContext& inRenderContext)
	: mGraphics(inGraphics)
	, mRenderDevice(inRenderDevice)
	, mRenderContext(inRenderContext)
{
}

/////////////// Accessors ///////////////

void Graphics3D::SetAsCurrentContext()
{
	mRenderDevice->SetCurrentContext(mRenderContext);
}

Graphics* Graphics3D::Get2D()
{
	return mGraphics;
}

bool Graphics3D::SupportsPixelShaders()
{
	return mRenderDevice->SupportsPixelShaders();
}

bool Graphics3D::SupportsVertexShaders()
{
	return mRenderDevice->SupportsVertexShaders();
}

bool Graphics3D::SupportsCubeMaps()
{
	return mRenderDevice->SupportsCubeMaps();
}

bool Graphics3D::SupportsVolumeMaps()
{
	return mRenderDevice->SupportsVolumeMaps();
}

bool Graphics3D::SupportsImageRenderTargets()
{
	return mRenderDevice->SupportsImageRenderTargets();
}

int Graphics3D::GetMaxTextureStages()
{
	return mRenderDevice->GetMaxTextureStages();
}

RenderEffect* Graphics3D::GetEffect(RenderEffectDefinition* inDefinition)
{
	return mRenderDevice->GetEffect(inDefinition);
}

/////////////// Drawing ///////////////

void Graphics3D::AdjustVertexUVsEx(uint32 theVertexFormat, SexyVertex* theVertices, int theVertexCount, int theVertexSize)
{
	SetAsCurrentContext();
	mRenderDevice->AdjustVertexUVsEx(theVertexFormat, theVertices, theVertexCount, theVertexSize);
}

void Graphics3D::DrawPrimitiveEx(uint32 theVertexFormat, EPrimitiveType thePrimitiveType, const SexyVertex* theVertices, int thePrimitiveCount, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, uint32 theFlags)
{
	SetAsCurrentContext();
	mRenderDevice->DrawPrimitiveEx(theVertexFormat, thePrimitiveType, theVertices, thePrimitiveCount, theColor, theDrawMode, tx, ty, blend, theFlags);
}

void Graphics3D::RenderMesh(Mesh* theMesh, const SexyMatrix4& theMatrix, const Color& theColor, bool doSetup)
{
	SetAsCurrentContext();
	mRenderDevice->RenderMesh(theMesh, theMatrix, theColor, doSetup);
}

void Graphics3D::SetBltDepth(float inDepth)
{
	SetAsCurrentContext();
	mRenderDevice->SetBltDepth(inDepth);
}

void Graphics3D::PushTransform(const SexyMatrix3& theTransform, bool concatenate)
{
	SetAsCurrentContext();
	mRenderDevice->PushTransform(theTransform, concatenate);
}

void Graphics3D::PopTransform()
{
	SetAsCurrentContext();
	mRenderDevice->PopTransform();
}

void Graphics3D::PopTransform(SexyMatrix3& theTransform)
{
	SetAsCurrentContext();
	mRenderDevice->PopTransform(theTransform);
}

void Graphics3D::ClearColorBuffer(const Color& inColor)
{
	SetAsCurrentContext();
	mRenderDevice->ClearColorBuffer(inColor);
}

void Graphics3D::ClearDepthBuffer()
{
	SetAsCurrentContext();
	mRenderDevice->ClearDepthBuffer();
}

/////////////// Render state ///////////////

void Graphics3D::SetDepthState(ECompareFunc inDepthTestFunc, bool inDepthWriteEnabled)
{
	SetAsCurrentContext();
	mRenderDevice->SetDepthState(inDepthTestFunc, inDepthWriteEnabled);
}

void Graphics3D::SetAlphaTest(ECompareFunc inAlphaTestFunc, int inRefAlpha)
{
	SetAsCurrentContext();
	mRenderDevice->SetAlphaTest(inAlphaTestFunc, inRefAlpha);
}

void Graphics3D::SetWireframe(bool inWireframe)
{
	SetAsCurrentContext();
	mRenderDevice->SetWireframe(inWireframe);
}

void Graphics3D::SetBlend(EBlendMode inSrcBlend, EBlendMode inDestBlend)
{
	SetAsCurrentContext();
	mRenderDevice->SetBlend(inSrcBlend, inDestBlend);
}

void Graphics3D::SetBackfaceCulling(bool inCullClockwise, bool inCullCounterClockwise)
{
	SetAsCurrentContext();
	mRenderDevice->SetBackfaceCulling(inCullClockwise, inCullCounterClockwise);
}

void Graphics3D::SetColorWriteState(bool inWriteRedEnabled, bool inWriteGreenEnabled, bool inWriteBlueEnabled, bool inWriteAlphaEnabled)
{
	SetAsCurrentContext();
	mRenderDevice->SetColorWriteState(inWriteRedEnabled, inWriteGreenEnabled, inWriteBlueEnabled, inWriteAlphaEnabled);
}

/////////////// Lighting ///////////////

void Graphics3D::SetLightingEnabled(bool inLightingEnabled, bool inSetDefaultMaterialState)
{
	SetAsCurrentContext();
	mRenderDevice->SetLightingEnabled(inLightingEnabled);
	if (inLightingEnabled && inSetDefaultMaterialState)
	{
		SetMaterialAmbient(Color::White, -1);
		SetMaterialDiffuse(Color::White, 0);
		SetMaterialSpecular(Color::White, -1, 0.0);
		SetMaterialEmissive(Color::Black, -1);
	}
}

void Graphics3D::SetLightEnabled(int inLightIndex, bool inEnabled)
{
	SetAsCurrentContext();
	mRenderDevice->SetLightEnabled(inLightIndex, inEnabled);
}

void Graphics3D::SetPointLight(int inLightIndex, const SexyVector3& inPos, const LightColors& inColors, float inRange, const SexyVector3& inAttenuation)
{
	SetAsCurrentContext();
	mRenderDevice->SetPointLight(inLightIndex, inPos, inColors, inRange, inAttenuation);
}

void Graphics3D::SetDirectionalLight(int inLightIndex, const SexyVector3& inDir, const LightColors& inColors)
{
	SetAsCurrentContext();
	mRenderDevice->SetDirectionalLight(inLightIndex, inDir, inColors);
}

void Graphics3D::SetGlobalAmbient(const Color& inColor)
{
	SetAsCurrentContext();
	mRenderDevice->SetGlobalAmbient(inColor);
}

void Graphics3D::SetMaterialAmbient(const Color& inColor, int inVertexColorComponent)
{
	SetAsCurrentContext();
	mRenderDevice->SetMaterialAmbient(inColor, inVertexColorComponent);
}

void Graphics3D::SetMaterialDiffuse(const Color& inColor, int inVertexColorComponent)
{
	SetAsCurrentContext();
	mRenderDevice->SetMaterialDiffuse(inColor, inVertexColorComponent);
}

void Graphics3D::SetMaterialSpecular(const Color& inColor, int inVertexColorComponent, float inPower)
{
	SetAsCurrentContext();
	mRenderDevice->SetMaterialSpecular(inColor, inVertexColorComponent, inPower);
}

void Graphics3D::SetMaterialEmissive(const Color& inColor, int inVertexColorComponent)
{
	SetAsCurrentContext();
	mRenderDevice->SetMaterialEmissive(inColor, inVertexColorComponent);
}

/////////////// Transforms ///////////////

void Graphics3D::SetWorldTransform(const SexyMatrix4* inMatrix)
{
	SetAsCurrentContext();
	mRenderDevice->SetWorldTransform(inMatrix);
}

void Graphics3D::SetViewTransform(const SexyMatrix4* inMatrix)
{
	SetAsCurrentContext();
	mRenderDevice->SetViewTransform(inMatrix);
}

void Graphics3D::SetProjectionTransform(const SexyMatrix4* inMatrix)
{
	SetAsCurrentContext();
	mRenderDevice->SetProjectionTransform(inMatrix);
}

void Graphics3D::SetTextureTransform(int inTextureIndex, const SexyMatrix4* inMatrix, int inNumDimensions)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureTransform(inTextureIndex, inMatrix, inNumDimensions);
}

/////////////// Textures ///////////////

bool Graphics3D::SetTexture(int inTextureIndex, Image* inImage)
{
	SetAsCurrentContext();
	return mRenderDevice->SetTexture(inTextureIndex, inImage);
}

void Graphics3D::SetTextureWrap(int inTextureIndex, bool inWrap)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureWrap(inTextureIndex, inWrap, inWrap);
}

void Graphics3D::SetTextureWrap(int inTextureIndex, bool inWrapU, bool inWrapV)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureWrap(inTextureIndex, inWrapU, inWrapV);
}

void Graphics3D::SetTextureLinearFilter(int inTextureIndex, bool inLinear)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureLinearFilter(inTextureIndex, inLinear);
}

void Graphics3D::SetTextureCoordSource(int inTextureIndex, int inUVComponent, ETexCoordGen inTexGen)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureCoordSource(inTextureIndex, inUVComponent, inTexGen);
}

void Graphics3D::SetTextureFactor(int inTextureFactor)
{
	SetAsCurrentContext();
	mRenderDevice->SetTextureFactor(inTextureFactor);
}

/////////////// Viewport and masking ///////////////

void Graphics3D::SetViewport(int theX, int theY, int theWidth, int theHeight, float theMinZ, float theMaxZ)
{
	SetAsCurrentContext();
	mRenderDevice->SetViewport((int)mGraphics->mTransX + theX, (int)mGraphics->mTransY + theY, theWidth, theHeight, theMinZ, theMaxZ);
}

void Graphics3D::SetMasking(EMaskMode inMaskMode, int inAlphaRef, float inFrontDepth, float inBackDepth)
{
	SetAsCurrentContext();
	switch (inMaskMode)
	{
		case MASKMODE_NONE:
			mRenderDevice->SetAlphaTest(COMPARE_ALWAYS, 0);
			mRenderDevice->SetDepthState(COMPARE_ALWAYS, false);
			mRenderDevice->SetBltDepth(inBackDepth);
			mRenderDevice->SetBlend(BLEND_DEFAULT, BLEND_DEFAULT);
			break;
		case MASKMODE_WRITE_MASKONLY:
		case MASKMODE_WRITE_MASKANDCOLOR:
			mRenderDevice->SetAlphaTest(COMPARE_GREATER, inAlphaRef);
			mRenderDevice->SetDepthState(COMPARE_ALWAYS, true);
			mRenderDevice->SetBltDepth(inFrontDepth);
			if (inMaskMode == MASKMODE_WRITE_MASKONLY)
				mRenderDevice->SetBlend(BLEND_ZERO, BLEND_ONE);
			else
				mRenderDevice->SetBlend(BLEND_DEFAULT, BLEND_DEFAULT);
			break;
		case MASKMODE_TEST_INSIDE:
		case MASKMODE_TEST_OUTSIDE:
			mRenderDevice->SetAlphaTest(COMPARE_GREATER, 0);
			mRenderDevice->SetDepthState((inMaskMode == MASKMODE_TEST_OUTSIDE) ? COMPARE_LESSEQUAL : COMPARE_GREATEREQUAL, false);
			mRenderDevice->SetBltDepth(inBackDepth);
			mRenderDevice->SetBlend(BLEND_DEFAULT, BLEND_DEFAULT);
			break;
	}
}

void Graphics3D::ClearMask()
{
	SetAsCurrentContext();
	mRenderDevice->ClearDepthBuffer();
}
