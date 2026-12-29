//
//  ActiveFontLayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/ResourceManager.h"
#include "SexyAppFramework/MemoryImage.h"

using namespace Sexy;

namespace Sexy
{
	extern uint32 FONT_PALETTES[8][256];
}

/////////////// Lifecycle ///////////////

ActiveFontLayer::ActiveFontLayer()
{
}

ActiveFontLayer::ActiveFontLayer(const ActiveFontLayer& theActiveFontLayer) :
    mBaseFontLayer(theActiveFontLayer.mBaseFontLayer),
    mUseAlphaCorrection(theActiveFontLayer.mUseAlphaCorrection),
    mScaledCharImageRects(theActiveFontLayer.mScaledCharImageRects),
    mColorStack(theActiveFontLayer.mColorStack)
{
    for (int i = 0; i < 8; i++)
        mScaledImages[i] = theActiveFontLayer.mScaledImages[i];
}

ActiveFontLayer::~ActiveFontLayer()
{
}

/////////////// Colors ///////////////

void ActiveFontLayer::PushColor(const Color& theColor)
{
    if (mColorStack.empty())
    {
        mColorStack.push_back(theColor);
    }
    else
    {
        Color aStackColor = mColorStack.back();
        Color aColor = Color(theColor.mRed * aStackColor.mRed / 255, theColor.mGreen * aStackColor.mGreen / 255, theColor.mBlue * aStackColor.mBlue / 255, theColor.mAlpha * aStackColor.mAlpha / 255);
        mColorStack.push_back(aColor);
    }
}

void ActiveFontLayer::PopColor()
{
    if (!mColorStack.empty())
        mColorStack.pop_back();
}

/////////////// Alpha correction ///////////////

ImagePtr ActiveFontLayer::GenerateAlphaCorrectedImage(int thePalette)
{
	ResourceManager::GetImageOptions anOptions;
	anOptions.mVariant = StrFormat("AltFontImage%d", thePalette);
	gSexyAppBase->mResourceManager->GetImage(mScaledImages[thePalette], "!" + mScaledImages[7]->mFilePath, &anOptions);

	MemoryImage* anImage = mScaledImages[thePalette]->Cast<MemoryImage>();
	MemoryImage* aSrcImage = mScaledImages[7]->Cast<MemoryImage>();
	if (anImage == NULL || aSrcImage == NULL)
		return RtId();

	anImage->Create(aSrcImage->mWidth, aSrcImage->mHeight);
	anImage->SetImageMode(true, true);

	int aSize = aSrcImage->mWidth * aSrcImage->mHeight;
	anImage->mColorTable = new uint32[256];
	anImage->mColorIndices = new uchar[aSize];
	if (aSrcImage->mColorTable != NULL)
	{
		memcpy(anImage->mColorIndices, aSrcImage->mColorIndices, aSize);
	}
	else
	{
		uint32* aBits = aSrcImage->GetBits();
		for (int i = 0; i < aSize; i++)
			anImage->mColorIndices[i] = aBits[i] >> 24;
	}
	memcpy(anImage->mColorTable, FONT_PALETTES[thePalette], sizeof(FONT_PALETTES[thePalette]));

	return mScaledImages[thePalette];
}
