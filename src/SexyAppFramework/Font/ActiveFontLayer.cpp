//
//  ActiveFontLayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"

using namespace Sexy;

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
