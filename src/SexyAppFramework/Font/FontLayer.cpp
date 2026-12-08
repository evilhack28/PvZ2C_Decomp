//
//  FontLayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

FontLayer::FontLayer()
{
	mFontData = NULL;
	mDrawMode = -1;
	mSpacing = 0;
	mPointSize = 0;
	mAscent = 0;
	mAscentPadding = 0;
	mMinPointSize = -1;
	mMaxPointSize = -1;
	mHeight = 0;
	mDefaultHeight = 0;
	mColorMult = Color::White;
	mColorAdd = Color(0, 0, 0, 0);
	mLineSpacingOffset = 0;
	mBaseOrder = 0;
	mImageIsWhite = false;
	mUseAlphaCorrection = true;
	mCharDataHashTable.mOrderedHash = ImageFont::mOrderedHash;
}

FontLayer::FontLayer(FontData* theFontData)
{
	mFontData = theFontData;
	mDrawMode = -1;
	mSpacing = 0;
	mPointSize = 0;
	mAscent = 0;
	mAscentPadding = 0;
	mMinPointSize = -1;
	mMaxPointSize = -1;
	mHeight = 0;
	mDefaultHeight = 0;
	mColorMult = Color::White;
	mColorAdd = Color(0, 0, 0, 0);
	mLineSpacingOffset = 0;
	mBaseOrder = 0;
	mImageIsWhite = false;
	mUseAlphaCorrection = true;
	mCharDataHashTable.mOrderedHash = ImageFont::mOrderedHash;
}

FontLayer::FontLayer(const FontLayer& theFontLayer) :
	mFontData(theFontLayer.mFontData),
	mRequiredTags(theFontLayer.mRequiredTags),
	mExcludedTags(theFontLayer.mExcludedTags),
	mImage(theFontLayer.mImage),
	mImageIsWhite(theFontLayer.mImageIsWhite),
	mDrawMode(theFontLayer.mDrawMode),
	mOffset(theFontLayer.mOffset),
	mSpacing(theFontLayer.mSpacing),
	mMinPointSize(theFontLayer.mMinPointSize),
	mMaxPointSize(theFontLayer.mMaxPointSize),
	mPointSize(theFontLayer.mPointSize),
	mAscent(theFontLayer.mAscent),
	mAscentPadding(theFontLayer.mAscentPadding),
	mHeight(theFontLayer.mHeight),
	mDefaultHeight(theFontLayer.mDefaultHeight),
	mColorMult(theFontLayer.mColorMult),
	mColorAdd(theFontLayer.mColorAdd),
	mLineSpacingOffset(theFontLayer.mLineSpacingOffset),
	mBaseOrder(theFontLayer.mBaseOrder),
	mExtendedInfo(theFontLayer.mExtendedInfo),
	mKerningData(theFontLayer.mKerningData),
	mCharDataHashTable(theFontLayer.mCharDataHashTable),
	mUseAlphaCorrection(theFontLayer.mUseAlphaCorrection),
	mLayerName(theFontLayer.mLayerName)
{
}

/////////////// Accessors ///////////////

CharData* FontLayer::GetCharData(SexyChar theChar)
{
	return mCharDataHashTable.GetCharData(theChar, true);
}
